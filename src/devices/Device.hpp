#pragma once

#include "../core/MacAddress.hpp"

#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

namespace net::devices {

    class Device {
    private:
        static std::unordered_set<std::string> usedNames_;

        std::string name_;
        net::core::MacAddress macAddress_;

    public:
        Device(std::string name, net::core::MacAddress macAddress);
        virtual ~Device();

        Device(const Device&) = delete;
        Device& operator=(const Device&) = delete;
        Device(Device&&) = delete;
        Device& operator=(Device&&) = delete;

        const std::string& getName() const;
        const net::core::MacAddress& getMacAddress() const;
        void setName(const std::string& name);

        virtual std::string getDeviceType() const = 0;
        virtual void connectPort(int localPort, Device& peer, int peerPort) = 0;
        virtual void receiveRawFrame(int incomingPort,
                                     const std::vector<std::uint8_t>& wireBytes) = 0;
    };

} // namespace net::devices
