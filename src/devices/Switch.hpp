#pragma once

#include "Device.hpp"
#include "../core/EthernetHeader.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

namespace net::devices {

    enum class PortMode {
        Access,
        Trunk
    };

    struct SwitchPort {
        int id = 0;
        PortMode mode = PortMode::Access;
        std::uint16_t vlan = 1;
        std::vector<std::uint16_t> allowedVlans;

        Device* peer = nullptr;
        int peerPort = 0;

        bool allowsVlan(std::uint16_t vid) const;
    };

    struct CamKey {
        net::core::MacAddress mac;
        std::uint16_t vlan = 1;

        auto operator<=>(const CamKey&) const = default;
    };

    struct CamEntry {
        int portId = 0;
        std::chrono::steady_clock::time_point lastSeen;
    };

    class Switch : public Device {
    private:
        std::map<int, SwitchPort> ports_;
        std::map<CamKey, CamEntry> camTable_;
        int macAgingSec_;

        void purgeExpiredCamEntries();
        void learnMac(const net::core::MacAddress& srcMac, std::uint16_t vlan, int portId);
        void forwardToPort(const SwitchPort& outPort,
                           const net::core::EthernetHeader& originalHeader,
                           const std::vector<std::uint8_t>& payload,
                           std::uint16_t vlanId) const;

    public:
        Switch(std::string name,
               net::core::MacAddress macAddress,
               std::size_t portCount = 8,
               int macAgingSec = 300);

        std::string getDeviceType() const override;
        void connectPort(int localPort, Device& peer, int peerPort) override;
        void receiveRawFrame(int incomingPort,
                             const std::vector<std::uint8_t>& wireBytes) override;

                             void configurePort(int portId,
                                                PortMode mode,
                                                std::uint16_t vlan,
                                                std::vector<std::uint16_t> allowedVlans = {});

                             std::size_t getPortCount() const;
                             const std::map<CamKey, CamEntry>& getCamTable() const;
                             void printCamTable() const;
    };

} // namespace net::devices
