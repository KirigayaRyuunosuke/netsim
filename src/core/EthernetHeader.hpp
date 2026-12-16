#pragma once

#include "FrameHeader.hpp"
#include "MacAddress.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace net::core {

    enum class EtherType : std::uint16_t {
        IPv4 = 0x0800,
        ARP = 0x0806,
        VLAN_8021Q = 0x8100
    };

    struct VlanTag8021Q {
        std::uint8_t pcp = 0;    // 3 bity (priorytet 802.1p, 0..7)
        bool dei = false;        // 1 bit (Drop Eligible Indicator)
        std::uint16_t vid = 1;   // 12 bitow (VLAN ID, 0..4095)

        std::uint16_t toTci() const;
        static VlanTag8021Q fromTci(std::uint16_t tci);
    };

    class EthernetHeader : public FrameHeader {
    private:
        MacAddress dstMac_;
        MacAddress srcMac_;
        std::optional<VlanTag8021Q> vlanTag_;
        std::uint16_t etherType_;

    public:
        EthernetHeader(MacAddress dstMac,
                       MacAddress srcMac,
                       std::uint16_t etherType,
                       std::optional<VlanTag8021Q> vlanTag = std::nullopt);

        EthernetHeader(MacAddress dstMac,
                       MacAddress srcMac,
                       EtherType etherType,
                       std::optional<VlanTag8021Q> vlanTag = std::nullopt);

        const MacAddress& getDstMac() const;
        const MacAddress& getSrcMac() const;
        std::uint16_t getEtherType() const;
        const std::optional<VlanTag8021Q>& getVlanTag() const;

        std::string getProtocolName() const override;
        std::size_t getSize() const override;
        std::string toString() const override;
        std::vector<std::uint8_t> serialize() const override;

        static EthernetHeader deserialize(std::span<const std::uint8_t> bytes);
    };

} // namespace net::core
