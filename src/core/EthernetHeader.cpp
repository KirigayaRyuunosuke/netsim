#include "EthernetHeader.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace net::core {

    namespace {

        void appendUint16BE(std::vector<std::uint8_t>& out, std::uint16_t value) {
            out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
            out.push_back(static_cast<std::uint8_t>(value & 0xFF));
        }

        std::uint16_t readUint16BE(std::span<const std::uint8_t> data, std::size_t offset) {
            return static_cast<std::uint16_t>(
                (static_cast<std::uint16_t>(data[offset]) << 8) | data[offset + 1]
            );
        }

    } // namespace

    std::uint16_t VlanTag8021Q::toTci() const {
        if (pcp > 7) {
            throw std::invalid_argument("PCP w 802.1Q musi byc w zakresie 0..7");
        }
        if (vid > 0x0FFF) {
            throw std::invalid_argument("VLAN ID w 802.1Q musi byc w zakresie 0..4095");
        }
        return static_cast<std::uint16_t>(
            ((static_cast<std::uint16_t>(pcp) & 0x07U) << 13) |
            ((dei ? 1U : 0U) << 12) |
            (vid & 0x0FFFU)
        );
    }

    VlanTag8021Q VlanTag8021Q::fromTci(std::uint16_t tci) {
        VlanTag8021Q tag;
        tag.pcp = static_cast<std::uint8_t>((tci >> 13) & 0x07U);
        tag.dei = ((tci >> 12) & 0x01U) != 0;
        tag.vid = static_cast<std::uint16_t>(tci & 0x0FFFU);
        return tag;
    }

    EthernetHeader::EthernetHeader(MacAddress dstMac,
                                   MacAddress srcMac,
                                   std::uint16_t etherType,
                                   std::optional<VlanTag8021Q> vlanTag)
    : dstMac_(dstMac),
    srcMac_(srcMac),
    vlanTag_(vlanTag),
    etherType_(etherType) {}

    EthernetHeader::EthernetHeader(MacAddress dstMac,
                                   MacAddress srcMac,
                                   EtherType etherType,
                                   std::optional<VlanTag8021Q> vlanTag)
    : EthernetHeader(dstMac, srcMac, static_cast<std::uint16_t>(etherType), vlanTag) {}

    const MacAddress& EthernetHeader::getDstMac() const {
        return dstMac_;
    }

    const MacAddress& EthernetHeader::getSrcMac() const {
        return srcMac_;
    }

    std::uint16_t EthernetHeader::getEtherType() const {
        return etherType_;
    }

    const std::optional<VlanTag8021Q>& EthernetHeader::getVlanTag() const {
        return vlanTag_;
    }

    std::string EthernetHeader::getProtocolName() const {
        return vlanTag_.has_value() ? "Ethernet II (IEEE 802.1Q)" : "Ethernet II";
    }

    std::size_t EthernetHeader::getSize() const {
        return vlanTag_.has_value() ? 18 : 14;
    }

    std::string EthernetHeader::toString() const {
        std::ostringstream oss;
        oss << getProtocolName()
        << " [src=" << srcMac_.toString()
        << ", dst=" << dstMac_.toString();
        if (vlanTag_.has_value()) {
            oss << ", vlan=" << vlanTag_->vid
            << ", pcp=" << static_cast<int>(vlanTag_->pcp);
        }
        oss << ", type=0x" << std::hex << etherType_ << "]";
        return oss.str();
    }

    std::vector<std::uint8_t> EthernetHeader::serialize() const {
        std::vector<std::uint8_t> buffer;
        buffer.reserve(getSize());

        const auto& dst = dstMac_.bytes();
        const auto& src = srcMac_.bytes();
        buffer.insert(buffer.end(), dst.begin(), dst.end());
        buffer.insert(buffer.end(), src.begin(), src.end());

        if (vlanTag_.has_value()) {
            appendUint16BE(buffer, static_cast<std::uint16_t>(EtherType::VLAN_8021Q));
            appendUint16BE(buffer, vlanTag_->toTci());
        }

        appendUint16BE(buffer, etherType_);
        return buffer;
    }

    EthernetHeader EthernetHeader::deserialize(std::span<const std::uint8_t> bytes) {
        if (bytes.size() < 14) {
            throw std::runtime_error("Za krotki naglowek Ethernet II (min 14 bajtow)");
        }

        std::array<std::uint8_t, 6> dst{};
        std::array<std::uint8_t, 6> src{};
        std::copy_n(bytes.begin(), 6, dst.begin());
        std::copy_n(bytes.begin() + 6, 6, src.begin());

        std::uint16_t typeOrTpid = readUint16BE(bytes, 12);
        if (typeOrTpid == static_cast<std::uint16_t>(EtherType::VLAN_8021Q)) {
            if (bytes.size() < 18) {
                throw std::runtime_error("Za krotki naglowek 802.1Q (min 18 bajtow)");
            }
            const auto vlan = VlanTag8021Q::fromTci(readUint16BE(bytes, 14));
            const std::uint16_t etherType = readUint16BE(bytes, 16);
            return EthernetHeader(MacAddress(dst), MacAddress(src), etherType, vlan);
        }

        return EthernetHeader(MacAddress(dst), MacAddress(src), typeOrTpid);
    }

} // namespace net::core
