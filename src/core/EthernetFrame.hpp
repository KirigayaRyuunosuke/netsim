#pragma once

#include "EthernetHeader.hpp"

#include <cstdint>
#include <span>
#include <vector>

namespace net::core {

    class EthernetFrame {
    private:
        EthernetHeader header_;
        std::vector<std::uint8_t> payload_;

    public:
        static constexpr std::size_t MIN_PAYLOAD_SIZE = 46;
        static constexpr std::size_t MAX_PAYLOAD_SIZE = 1500;

        EthernetFrame(EthernetHeader header, std::vector<std::uint8_t> payload);

        const EthernetHeader& getHeader() const;
        const std::vector<std::uint8_t>& getPayload() const;

        std::vector<std::uint8_t> toWireBytes(bool withPaddingAndFcs = true) const;
        static EthernetFrame fromWireBytes(std::span<const std::uint8_t> wireBytes,
                                           bool hasFcs = true);

        static std::uint32_t calculateCrc32(std::span<const std::uint8_t> data);
    };

} // namespace net::core
