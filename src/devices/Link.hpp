#pragma once

#include "devices/Device.hpp"

namespace net::devices {

    class Link {
    public:
        static void connect(Device& a, int portA, Device& b, int portB) {
            a.connectPort(portA, b, portB);
            b.connectPort(portB, a, portA);
        }
    };

} // namespace net::devices
