#include "MacAddress.hpp"

#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace net::core {

    namespace {

        std::uint8_t parseHexNibble(char c) {
            if (c >= '0' && c <= '9') return static_cast<std::uint8_t>(c - '0');
            if (c >= 'a' && c <= 'f') return static_cast<std::uint8_t>(c - 'a' + 10);
            if (c >= 'A' && c <= 'F') return static_cast<std::uint8_t>(c - 'A' + 10);
            throw std::invalid_argument("Nieprawidlowy znak hex w adresie MAC");
        }

    } // namespace

    MacAddress::MacAddress(std::array<std::uint8_t, 6> bytes) : bytes_(bytes) {}

    MacAddress MacAddress::fromString(const std::string& mac) {
        if (mac.size() != 17) {
            throw std::invalid_argument("Nieprawidlowa dlugosc adresu MAC: " + mac);
        }

        std::array<std::uint8_t, 6> result{};
        for (std::size_t i = 0; i < 6; ++i) {
            const std::size_t pos = i * 3;
            const std::uint8_t high = parseHexNibble(mac[pos]);
            const std::uint8_t low = parseHexNibble(mac[pos + 1]);
            result[i] = static_cast<std::uint8_t>((high << 4) | low);

            if (i < 5 && mac[pos + 2] != ':' && mac[pos + 2] != '-') {
                throw std::invalid_argument("Nieprawidlowy separator w adresie MAC: " + mac);
            }
        }
        return MacAddress(result);
    }

    MacAddress MacAddress::broadcast() {
        return MacAddress({0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF});
    }

    const std::array<std::uint8_t, 6>& MacAddress::bytes() const {
        return bytes_;
    }

    bool MacAddress::isBroadcast() const {
        return std::all_of(bytes_.begin(), bytes_.end(), [](std::uint8_t b) { return b == 0xFF; });
    }

    bool MacAddress::isMulticast() const {
        return (bytes_[0] & 0x01) != 0;
    }

    std::string MacAddress::toString() const {
        char buf[18]{};
        std::snprintf(buf, sizeof(buf), "%02x:%02x:%02x:%02x:%02x:%02x",
                      bytes_[0], bytes_[1], bytes_[2], bytes_[3], bytes_[4], bytes_[5]);
        return std::string(buf);
    }

} // namespace net::core
