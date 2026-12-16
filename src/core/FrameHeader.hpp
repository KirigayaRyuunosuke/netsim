#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace net::core {

    class FrameHeader {
    public:
        virtual ~FrameHeader();

        virtual std::string getProtocolName() const = 0;
        virtual std::size_t getSize() const = 0;
        virtual std::string toString() const = 0;
        virtual std::vector<std::uint8_t> serialize() const = 0;
    };

} // namespace net::core
