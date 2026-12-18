#pragma once

#include "core/EthernetHeader.hpp"
#include "devices/Device.hpp"

#include <cstdint>
#include <vector>

namespace net::devices {

    class Host : public Device {
    private:
        Device* peer_ = nullptr;
        int peerPort_ = 0;

    public:
        Host(std::string name, net::core::MacAddress macAddress);

        std::string getDeviceType() const override;
        void connectPort(int localPort, Device& peer, int peerPort) override;
        void receiveRawFrame(int incomingPort,
                             const std::vector<std::uint8_t>& wireBytes) override;

                             bool isConnected() const;
                             void sendFrame(const net::core::MacAddress& dstMac,
                                            net::core::EtherType etherType,
                                            const std::vector<std::uint8_t>& payload) const;
    };

} // namespace net::devices
