#include "Host.hpp"
#include "../core/EthernetFrame.hpp"

#include <iostream>
#include <stdexcept>

namespace net::devices {

Host::Host(std::string name, net::core::MacAddress macAddress)
    : Device(std::move(name), macAddress) {}

std::string Host::getDeviceType() const {
    return "Host";
}

void Host::connectPort(int localPort, Device& peer, int peerPort) {
    if (localPort != 0) {
        throw std::out_of_range("Host '" + getName() + "' posiada tylko port 0");
    }
    if (peer_ != nullptr) {
        throw std::runtime_error("Port 0 hosta '" + getName() + "' jest juz podlaczony");
    }
    peer_ = &peer;
    peerPort_ = peerPort;
}

bool Host::isConnected() const {
    return peer_ != nullptr;
}

void Host::setIpConfig(net::core::IpAddress ip, net::core::IpAddress netmask) {
    ipAddress_ = ip;
    netmask_ = netmask;
}

const net::core::IpAddress& Host::getIpAddress() const {
    return ipAddress_;
}

const net::core::IpAddress& Host::getNetmask() const {
    return netmask_;
}

void Host::purgeExpiredArp() {
    const auto now = std::chrono::steady_clock::now();
    for (auto it = arpCache_.begin(); it != arpCache_.end();) {
        if (now >= it->second.expiresAt) {
            it = arpCache_.erase(it);
        } else {
            ++it;
        }
    }
}

void Host::updateArpCache(const net::core::IpAddress& ip, const net::core::MacAddress& mac) {
    if (ip.isUnspecified() || mac.isMulticast()) {
        return;
    }
    arpCache_[ip] = ArpCacheEntry{
        mac,
        std::chrono::steady_clock::now() + std::chrono::seconds(arpTtlSec_)
    };
}

void Host::sendFrame(const net::core::MacAddress& dstMac,
                     net::core::EtherType etherType,
                     const std::vector<std::uint8_t>& payload) const {
    if (peer_ == nullptr) {
        throw std::runtime_error("Host '" + getName() + "' nie jest podlaczony do sieci");
    }

    net::core::EthernetHeader header(dstMac, getMacAddress(), etherType);
    net::core::EthernetFrame frame(header, payload);
    const auto wireBytes = frame.toWireBytes(true);

    std::cout << "[" << getName() << "] TX -> dst=" << dstMac.toString()
              << " (" << wireBytes.size() << " B)\n";

    peer_->receiveRawFrame(peerPort_, wireBytes);
}

void Host::sendArpRequest(const net::core::IpAddress& targetIp) const {
    if (ipAddress_.isUnspecified()) {
        throw std::runtime_error("Host '" + getName() + "' nie ma skonfigurowanego adresu IP");
    }

    const auto arp = net::protocols::ArpPacket::makeRequest(
        getMacAddress(), ipAddress_, targetIp
    );
    std::cout << "[" << getName() << "] " << arp.toString() << "\n";
    sendFrame(net::core::MacAddress::broadcast(), net::core::EtherType::ARP, arp.serialize());
}

std::optional<net::core::MacAddress> Host::resolveArp(const net::core::IpAddress& targetIp) {
    purgeExpiredArp();
    if (auto it = arpCache_.find(targetIp); it != arpCache_.end()) {
        return it->second.mac;
    }

    sendArpRequest(targetIp);

    if (auto it = arpCache_.find(targetIp); it != arpCache_.end()) {
        return it->second.mac;
    }
    return std::nullopt;
}

void Host::handleArp(const std::vector<std::uint8_t>& payload) {
    const auto arp = net::protocols::ArpPacket::deserialize(payload);

    if (arp.getOperation() == net::protocols::ArpOperation::Request) {
        // Odpowiadamy tylko, jesli pytanie dotyczy naszego IP
        if (!ipAddress_.isUnspecified() && arp.getTargetIp() == ipAddress_) {
            updateArpCache(arp.getSenderIp(), arp.getSenderMac());

            const auto reply = net::protocols::ArpPacket::makeReply(
                getMacAddress(), ipAddress_, arp.getSenderMac(), arp.getSenderIp()
            );
            std::cout << "[" << getName() << "] " << reply.toString() << "\n";
            sendFrame(arp.getSenderMac(), net::core::EtherType::ARP, reply.serialize());
        }
    } else if (arp.getOperation() == net::protocols::ArpOperation::Reply) {
        if (!ipAddress_.isUnspecified() && arp.getTargetIp() == ipAddress_) {
            std::cout << "[" << getName() << "] Odebrano: " << arp.toString() << "\n";
            updateArpCache(arp.getSenderIp(), arp.getSenderMac());
        }
    }
}

void Host::receiveRawFrame(int /*incomingPort*/,
                           const std::vector<std::uint8_t>& wireBytes) {
    const auto frame = net::core::EthernetFrame::fromWireBytes(wireBytes, true);
    const auto& hdr = frame.getHeader();

    if (hdr.getDstMac() != getMacAddress() && !hdr.getDstMac().isBroadcast()) {
        return;
    }

    if (hdr.getEtherType() == static_cast<std::uint16_t>(net::core::EtherType::ARP)) {
        handleArp(frame.getPayload());
    }
}

void Host::printArpCache() const {
    std::cout << "=== ARP Cache (" << getName() << ") ===\n";
    for (const auto& [ip, entry] : arpCache_) {
        std::cout << " IP=" << ip.toString() << " -> MAC=" << entry.mac.toString() << "\n";
    }
}

} // namespace net::devices
