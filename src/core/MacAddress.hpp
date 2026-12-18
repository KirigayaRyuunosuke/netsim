#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <string>

namespace net::core {

    class MacAddress {
    private:
        std::array<std::uint8_t, 6> bytes_{};

    public:
        MacAddress() = default;
        explicit MacAddress(std::array<std::uint8_t, 6> bytes);

        static MacAddress fromString(const std::string& mac);
        static MacAddress broadcast();

        const std::array<std::uint8_t, 6>& bytes() const;
        bool isBroadcast() const;
        bool isMulticast() const;
        std::string toString() const;

        auto operator<=>(const MacAddress& other) const = default;
    };

} // namespace net::core
