#pragma once

#include "../core/EthernetHeader.hpp"
#include "../core/IpAddress.hpp"
#include "../protocols/ArpPacket.hpp"
#include "Device.hpp"

#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace net::devices {

struct ArpCacheEntry {
    net::core::MacAddress mac;
    std::chrono::steady_clock::time_point expiresAt;
};

class Host : public Device {
private:
    Device* peer_ = nullptr;
    int peerPort_ = 0;

    net::core::IpAddress ipAddress_;
    net::core::IpAddress netmask_{std::array<std::uint8_t, 4>{255, 255, 255, 0}};
    std::map<net::core::IpAddress, ArpCacheEntry> arpCache_;
    int arpTtlSec_ = 60;

    void purgeExpiredArp();
    void updateArpCache(const net::core::IpAddress& ip, const net::core::MacAddress& mac);
    void handleArp(const std::vector<std::uint8_t>& payload);

public:
    Host(std::string name, net::core::MacAddress macAddress);

    std::string getDeviceType() const override;
    void connectPort(int localPort, Device& peer, int peerPort) override;
    void receiveRawFrame(int incomingPort,
                         const std::vector<std::uint8_t>& wireBytes) override;

    bool isConnected() const;
    void setIpConfig(net::core::IpAddress ip, net::core::IpAddress netmask);
    const net::core::IpAddress& getIpAddress() const;
    const net::core::IpAddress& getNetmask() const;

    void sendFrame(const net::core::MacAddress& dstMac,
                   net::core::EtherType etherType,
                   const std::vector<std::uint8_t>& payload) const;

    void sendArpRequest(const net::core::IpAddress& targetIp) const;
    std::optional<net::core::MacAddress> resolveArp(const net::core::IpAddress& targetIp);
    void printArpCache() const;
};

} // namespace net::devices
