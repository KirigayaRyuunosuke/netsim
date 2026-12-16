#include "EthernetFrame.hpp"

#include <stdexcept>
#include <utility>

namespace net::core {

    EthernetFrame::EthernetFrame(EthernetHeader header, std::vector<std::uint8_t> payload)
    : header_(std::move(header)), payload_(std::move(payload)) {
        if (payload_.size() > MAX_PAYLOAD_SIZE) {
            throw std::invalid_argument("Payload przekracza MTU Ethernet II (1500 B)");
        }
    }

    const EthernetHeader& EthernetFrame::getHeader() const {
        return header_;
    }

    const std::vector<std::uint8_t>& EthernetFrame::getPayload() const {
        return payload_;
    }

    std::vector<std::uint8_t> EthernetFrame::toWireBytes(bool withPaddingAndFcs) const {
        std::vector<std::uint8_t> frame = header_.serialize();
        frame.insert(frame.end(), payload_.begin(), payload_.end());

        if (withPaddingAndFcs) {
            if (payload_.size() < MIN_PAYLOAD_SIZE) {
                frame.resize(header_.getSize() + MIN_PAYLOAD_SIZE, 0x00);
            }
            const std::uint32_t fcs = calculateCrc32(frame);
            frame.push_back(static_cast<std::uint8_t>(fcs & 0xFFU));
            frame.push_back(static_cast<std::uint8_t>((fcs >> 8) & 0xFFU));
            frame.push_back(static_cast<std::uint8_t>((fcs >> 16) & 0xFFU));
            frame.push_back(static_cast<std::uint8_t>((fcs >> 24) & 0xFFU));
        }

        return frame;
    }

    EthernetFrame EthernetFrame::fromWireBytes(std::span<const std::uint8_t> wireBytes,
                                               bool hasFcs) {
        if (hasFcs) {
            if (wireBytes.size() < 64) {
                throw std::runtime_error("Ramka Eth2 z FCS ma mniej niz 64 bajty");
            }
            const auto body = wireBytes.subspan(0, wireBytes.size() - 4);
            const std::uint32_t expectedFcs = calculateCrc32(body);

            const std::size_t off = wireBytes.size() - 4;
            const std::uint32_t actualFcs =
            static_cast<std::uint32_t>(wireBytes[off]) |
            (static_cast<std::uint32_t>(wireBytes[off + 1]) << 8) |
            (static_cast<std::uint32_t>(wireBytes[off + 2]) << 16) |
            (static_cast<std::uint32_t>(wireBytes[off + 3]) << 24);

            if (actualFcs != expectedFcs) {
                throw std::runtime_error("Blad sumy kontrolnej FCS (CRC-32) ramki Ethernet");
            }
            wireBytes = body;
        }

        EthernetHeader header = EthernetHeader::deserialize(wireBytes);
        const auto payloadSpan = wireBytes.subspan(header.getSize());
        std::vector<std::uint8_t> payload(payloadSpan.begin(), payloadSpan.end());

        return EthernetFrame(std::move(header), std::move(payload));
                                               }

                                               std::uint32_t EthernetFrame::calculateCrc32(std::span<const std::uint8_t> data) {
                                                   std::uint32_t crc = 0xFFFFFFFFU;
                                                   for (std::uint8_t byte : data) {
                                                       crc ^= byte;
                                                       for (int i = 0; i < 8; ++i) {
                                                           crc = (crc & 1U) ? ((crc >> 1) ^ 0xEDB88320U) : (crc >> 1);
                                                       }
                                                   }
                                                   return crc ^ 0xFFFFFFFFU;
                                               }

} // namespace net::core
