#include "devices/Host.hpp"
#include "core/EthernetFrame.hpp"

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

void Host::sendFrame(const net::core::MacAddress& dstMac,
                     net::core::EtherType etherType,
                     const std::vector<std::uint8_t>& payload) const {
    if (peer_ == nullptr) {
        throw std::runtime_error("Host '" + getName() + "' nie jest podlaczony do sieci");
    }

    net::core::EthernetHeader header(dstMac, getMacAddress(), etherType);
    net::core::EthernetFrame frame(header, payload);
    const auto wireBytes = frame.toWireBytes(true);

    std::cout << "[" << getName() << "] Wysyla ramke -> dst=" << dstMac.toString()
              << " (" << wireBytes.size() << " B)\n";

    peer_->receiveRawFrame(peerPort_, wireBytes);
}

void Host::receiveRawFrame(int /*incomingPort*/,
                           const std::vector<std::uint8_t>& wireBytes) {
    const auto frame = net::core::EthernetFrame::fromWireBytes(wireBytes, true);
    const auto& hdr = frame.getHeader();

    // Karta sieciowa L2 akceptuje tylko ramki do siebie lub broadcast
    if (hdr.getDstMac() != getMacAddress() && !hdr.getDstMac().isBroadcast()) {
        return;
    }

    std::cout << "[" << getName() << "] Odebrano ramke! " << hdr.toString() << "\n";
}

} // namespace net::devices
