#pragma once

#include "core/MacAddress.hpp"

#include <string>

namespace net::devices {

    class Device {
    private:
        std::string name_;
        net::core::MacAddress macAddress_;

    public:
        Device(std::string name, net::core::MacAddress macAddress);
        virtual ~Device();

        const std::string& getName() const;
        const net::core::MacAddress& getMacAddress() const;
        void setName(const std::string& name);

        virtual std::string getDeviceType() const = 0;
    };

} // namespace net::devices
