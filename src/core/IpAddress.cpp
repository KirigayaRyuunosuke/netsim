#include "IpAddress.hpp"

#include <cstdio>
#include <stdexcept>

namespace net::core {

    IpAddress::IpAddress(std::array<std::uint8_t, 4> bytes) : bytes_(bytes) {}

    IpAddress IpAddress::fromString(const std::string& ip) {
        std::array<std::uint8_t, 4> result{};
        std::size_t idx = 0;

        for (int part = 0; part < 4; ++part) {
            if (idx >= ip.size() || ip[idx] < '0' || ip[idx] > '9') {
                throw std::invalid_argument("Nieprawidlowy format IPv4: " + ip);
            }

            int value = 0;
            while (idx < ip.size() && ip[idx] >= '0' && ip[idx] <= '9') {
                value = value * 10 + (ip[idx] - '0');
                if (value > 255) {
                    throw std::invalid_argument("Oktet IPv4 poza zakresem 0..255: " + ip);
                }
                ++idx;
            }

            result[static_cast<std::size_t>(part)] = static_cast<std::uint8_t>(value);

            if (part < 3) {
                if (idx >= ip.size() || ip[idx] != '.') {
                    throw std::invalid_argument("Nieprawidlowy format IPv4: " + ip);
                }
                ++idx;
            }
        }

        if (idx != ip.size()) {
            throw std::invalid_argument("Nadmiarowe znaki w adresie IPv4: " + ip);
        }

        return IpAddress(result);
    }

    IpAddress IpAddress::fromUint32(std::uint32_t value) {
        return IpAddress({
            static_cast<std::uint8_t>((value >> 24) & 0xFFU),
                         static_cast<std::uint8_t>((value >> 16) & 0xFFU),
                         static_cast<std::uint8_t>((value >> 8) & 0xFFU),
                         static_cast<std::uint8_t>(value & 0xFFU)
        });
    }

    const std::array<std::uint8_t, 4>& IpAddress::bytes() const {
        return bytes_;
    }

    std::uint32_t IpAddress::toUint32() const {
        return (static_cast<std::uint32_t>(bytes_[0]) << 24) |
        (static_cast<std::uint32_t>(bytes_[1]) << 16) |
        (static_cast<std::uint32_t>(bytes_[2]) << 8) |
        static_cast<std::uint32_t>(bytes_[3]);
    }

    bool IpAddress::isUnspecified() const {
        return bytes_ == std::array<std::uint8_t, 4>{0, 0, 0, 0};
    }

    bool IpAddress::isBroadcast() const {
        return bytes_ == std::array<std::uint8_t, 4>{255, 255, 255, 255};
    }

    std::string IpAddress::toString() const {
        char buf[16]{};
        std::snprintf(buf, sizeof(buf), "%u.%u.%u.%u",
                      bytes_[0], bytes_[1], bytes_[2], bytes_[3]);
        return std::string(buf);
    }

} // namespace net::core
