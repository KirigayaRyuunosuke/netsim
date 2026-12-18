#pragma once

#include "../core/FrameHeader.hpp"
#include "../core/IpAddress.hpp"
#include "../core/MacAddress.hpp"

#include <cstdint>
#include <vector>

namespace net::protocols {

    enum class ArpOperation : std::uint16_t {
        Request = 1,
        Reply = 2
    };

    class ArpPacket : public net::core::FrameHeader {
    private:
        std::uint16_t hardwareType_ = 1;      // Ethernet
        std::uint16_t protocolType_ = 0x0800; // IPv4
        std::uint8_t hardwareLen_ = 6;
        std::uint8_t protocolLen_ = 4;
        ArpOperation operation_;
        net::core::MacAddress senderMac_;
        net::core::IpAddress senderIp_;
        net::core::MacAddress targetMac_;
        net::core::IpAddress targetIp_;

    public:
        static constexpr std::size_t PACKET_SIZE = 28;

        ArpPacket(ArpOperation operation,
                  net::core::MacAddress senderMac,
                  net::core::IpAddress senderIp,
                  net::core::MacAddress targetMac,
                  net::core::IpAddress targetIp);

        static ArpPacket makeRequest(net::core::MacAddress senderMac,
                                     net::core::IpAddress senderIp,
                                     net::core::IpAddress targetIp);

        static ArpPacket makeReply(net::core::MacAddress senderMac,
                                   net::core::IpAddress senderIp,
                                   net::core::MacAddress targetMac,
                                   net::core::IpAddress targetIp);

        ArpOperation getOperation() const;
        const net::core::MacAddress& getSenderMac() const;
        const net::core::IpAddress& getSenderIp() const;
        const net::core::MacAddress& getTargetMac() const;
        const net::core::IpAddress& getTargetIp() const;

        std::string getProtocolName() const override;
        std::size_t getSize() const override;
        std::string toString() const override;
        std::vector<std::uint8_t> serialize() const override;

        static ArpPacket deserialize(const std::vector<std::uint8_t>& bytes);
    };

} // namespace net::protocols
