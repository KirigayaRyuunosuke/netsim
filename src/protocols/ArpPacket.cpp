#include "ArpPacket.hpp"

#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace net::protocols {

namespace {

void appendUint16BE(std::vector<std::uint8_t>& out, std::uint16_t value) {
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFFU));
    out.push_back(static_cast<std::uint8_t>(value & 0xFFU));
}

std::uint16_t readUint16BE(const std::vector<std::uint8_t>& data, std::size_t offset) {
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(data[offset]) << 8) | data[offset + 1]
    );
}

} // namespace

ArpPacket::ArpPacket(ArpOperation operation,
                     net::core::MacAddress senderMac,
                     net::core::IpAddress senderIp,
                     net::core::MacAddress targetMac,
                     net::core::IpAddress targetIp)
    : operation_(operation),
      senderMac_(senderMac),
      senderIp_(senderIp),
      targetMac_(targetMac),
      targetIp_(targetIp) {}

ArpPacket ArpPacket::makeRequest(net::core::MacAddress senderMac,
                                 net::core::IpAddress senderIp,
                                 net::core::IpAddress targetIp) {
    return ArpPacket(
        ArpOperation::Request,
        senderMac,
        senderIp,
        net::core::MacAddress(), // 00:00:00:00:00:00
        targetIp
    );
}

ArpPacket ArpPacket::makeReply(net::core::MacAddress senderMac,
                               net::core::IpAddress senderIp,
                               net::core::MacAddress targetMac,
                               net::core::IpAddress targetIp) {
    return ArpPacket(ArpOperation::Reply, senderMac, senderIp, targetMac, targetIp);
}

ArpOperation ArpPacket::getOperation() const { return operation_; }
const net::core::MacAddress& ArpPacket::getSenderMac() const { return senderMac_; }
const net::core::IpAddress& ArpPacket::getSenderIp() const { return senderIp_; }
const net::core::MacAddress& ArpPacket::getTargetMac() const { return targetMac_; }
const net::core::IpAddress& ArpPacket::getTargetIp() const { return targetIp_; }

std::string ArpPacket::getProtocolName() const {
    return "ARP";
}

std::size_t ArpPacket::getSize() const {
    return PACKET_SIZE;
}

std::string ArpPacket::toString() const {
    std::ostringstream oss;
    if (operation_ == ArpOperation::Request) {
        oss << "ARP Request: Who has " << targetIp_.toString()
            << "? Tell " << senderIp_.toString()
            << " (" << senderMac_.toString() << ")";
    } else {
        oss << "ARP Reply: " << senderIp_.toString()
            << " is at " << senderMac_.toString()
            << " (to " << targetIp_.toString() << ")";
    }
    return oss.str();
}

std::vector<std::uint8_t> ArpPacket::serialize() const {
    std::vector<std::uint8_t> out;
    out.reserve(PACKET_SIZE);

    appendUint16BE(out, hardwareType_);
    appendUint16BE(out, protocolType_);
    out.push_back(hardwareLen_);
    out.push_back(protocolLen_);
    appendUint16BE(out, static_cast<std::uint16_t>(operation_));

    const auto& sha = senderMac_.bytes();
    const auto& spa = senderIp_.bytes();
    const auto& tha = targetMac_.bytes();
    const auto& tpa = targetIp_.bytes();

    out.insert(out.end(), sha.begin(), sha.end());
    out.insert(out.end(), spa.begin(), spa.end());
    out.insert(out.end(), tha.begin(), tha.end());
    out.insert(out.end(), tpa.begin(), tpa.end());

    return out;
}

ArpPacket ArpPacket::deserialize(const std::vector<std::uint8_t>& bytes) {
    if (bytes.size() < PACKET_SIZE) {
        throw std::runtime_error("Za krotki pakiet ARP (min 28 bajtow)");
    }

    const std::uint16_t htype = readUint16BE(bytes, 0);
    const std::uint16_t ptype = readUint16BE(bytes, 2);
    const std::uint8_t hlen = bytes[4];
    const std::uint8_t plen = bytes[5];
    const std::uint16_t oper = readUint16BE(bytes, 6);

    if (htype != 1 || ptype != 0x0800 || hlen != 6 || plen != 4) {
        throw std::runtime_error("Nieobslugiwany typ sprzetu/protokolu w ARP");
    }
    if (oper != 1 && oper != 2) {
        throw std::runtime_error("Nieprawidlowa operacja ARP");
    }

    std::array<std::uint8_t, 6> sha{};
    std::array<std::uint8_t, 4> spa{};
    std::array<std::uint8_t, 6> tha{};
    std::array<std::uint8_t, 4> tpa{};

    std::copy_n(bytes.begin() + 8, 6, sha.begin());
    std::copy_n(bytes.begin() + 14, 4, spa.begin());
    std::copy_n(bytes.begin() + 18, 6, tha.begin());
    std::copy_n(bytes.begin() + 24, 4, tpa.begin());

    return ArpPacket(
        static_cast<ArpOperation>(oper),
        net::core::MacAddress(sha),
        net::core::IpAddress(spa),
        net::core::MacAddress(tha),
        net::core::IpAddress(tpa)
    );
}

} // namespace net::protocols
