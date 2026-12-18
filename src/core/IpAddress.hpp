#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <string>

namespace net::core {

    class IpAddress {
    private:
        std::array<std::uint8_t, 4> bytes_{};

    public:
        IpAddress() = default;
        explicit IpAddress(std::array<std::uint8_t, 4> bytes);

        static IpAddress fromString(const std::string& ip);
        static IpAddress fromUint32(std::uint32_t value);

        const std::array<std::uint8_t, 4>& bytes() const;
        std::uint32_t toUint32() const;
        bool isUnspecified() const; // 0.0.0.0
        bool isBroadcast() const;   // 255.255.255.255
        std::string toString() const;

        auto operator<=>(const IpAddress& other) const = default;
    };

} // namespace net::core
