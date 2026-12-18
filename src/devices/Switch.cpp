#include "Switch.hpp"
#include "core/EthernetFrame.hpp"
#include "core/EthernetHeader.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace net::devices {

bool SwitchPort::allowsVlan(std::uint16_t vid) const {
    if (mode == PortMode::Access) {
        return vlan == vid;
    }
    return std::find(allowedVlans.begin(), allowedVlans.end(), vid) != allowedVlans.end();
}

Switch::Switch(std::string name,
               net::core::MacAddress macAddress,
               std::size_t portCount,
               int macAgingSec)
    : Device(std::move(name), macAddress), macAgingSec_(macAgingSec) {
    if (portCount == 0) {
        throw std::invalid_argument("Switch musi miec co najmniej 1 port");
    }
    for (std::size_t i = 1; i <= portCount; ++i) {
        SwitchPort port;
        port.id = static_cast<int>(i);
        ports_[port.id] = port;
    }
}

std::string Switch::getDeviceType() const {
    return "Switch";
}

std::size_t Switch::getPortCount() const {
    return ports_.size();
}

const std::map<CamKey, CamEntry>& Switch::getCamTable() const {
    return camTable_;
}

void Switch::configurePort(int portId,
                           PortMode mode,
                           std::uint16_t vlan,
                           std::vector<std::uint16_t> allowedVlans) {
    auto it = ports_.find(portId);
    if (it == ports_.end()) {
        throw std::out_of_range("Switch '" + getName() + "' nie ma portu " + std::to_string(portId));
    }
    it->second.mode = mode;
    it->second.vlan = vlan;
    it->second.allowedVlans = std::move(allowedVlans);
}

void Switch::connectPort(int localPort, Device& peer, int peerPort) {
    auto it = ports_.find(localPort);
    if (it == ports_.end()) {
        throw std::out_of_range("Switch '" + getName() + "' nie ma portu " + std::to_string(localPort));
    }
    if (it->second.peer != nullptr) {
        throw std::runtime_error("Port " + std::to_string(localPort) +
                                 " switcha '" + getName() + "' jest juz zajety");
    }
    it->second.peer = &peer;
    it->second.peerPort = peerPort;
}

void Switch::purgeExpiredCamEntries() {
    const auto now = std::chrono::steady_clock::now();
    for (auto it = camTable_.begin(); it != camTable_.end();) {
        const auto age = std::chrono::duration_cast<std::chrono::seconds>(now - it->second.lastSeen);
        if (age.count() >= macAgingSec_) {
            it = camTable_.erase(it);
        } else {
            ++it;
        }
    }
}

void Switch::learnMac(const net::core::MacAddress& srcMac, std::uint16_t vlan, int portId) {
    if (srcMac.isMulticast()) {
        return; // Switch nigdy nie uczy sie adresu grupowego jako zrodla
    }
    camTable_[CamKey{srcMac, vlan}] = CamEntry{portId, std::chrono::steady_clock::now()};
}

void Switch::forwardToPort(const SwitchPort& outPort,
                           const net::core::EthernetHeader& originalHeader,
                           const std::vector<std::uint8_t>& payload,
                           std::uint16_t vlanId) const {
    if (outPort.peer == nullptr || !outPort.allowsVlan(vlanId)) {
        return;
    }

    std::optional<net::core::VlanTag8021Q> outTag = std::nullopt;
    if (outPort.mode == PortMode::Trunk) {
        outTag = net::core::VlanTag8021Q{0, false, vlanId};
    }

    net::core::EthernetHeader outHeader(
        originalHeader.getDstMac(),
        originalHeader.getSrcMac(),
        originalHeader.getEtherType(),
        outTag
    );

    net::core::EthernetFrame outFrame(outHeader, payload);
    outPort.peer->receiveRawFrame(outPort.peerPort, outFrame.toWireBytes(true));
}

void Switch::receiveRawFrame(int incomingPort,
                             const std::vector<std::uint8_t>& wireBytes) {
    auto portIt = ports_.find(incomingPort);
    if (portIt == ports_.end()) {
        throw std::out_of_range("Nieznany port wejsciowy: " + std::to_string(incomingPort));
    }

    const SwitchPort& inPort = portIt->second;
    const auto frame = net::core::EthernetFrame::fromWireBytes(wireBytes, true);
    const auto& hdr = frame.getHeader();

    // Ustalenie VLAN-u dla przychodzacej ramki
    std::uint16_t vlanId = inPort.vlan;
    if (inPort.mode == PortMode::Access) {
        if (hdr.getVlanTag().has_value() && hdr.getVlanTag()->vid != inPort.vlan) {
            return; // Ramka z obcego VLAN-u na porcie access -> odrzucamy
        }
    } else {
        if (hdr.getVlanTag().has_value()) {
            vlanId = hdr.getVlanTag()->vid;
        }
        if (!inPort.allowsVlan(vlanId)) {
            return; // VLAN niedozwolony na trunku
        }
    }

    purgeExpiredCamEntries();
    learnMac(hdr.getSrcMac(), vlanId, incomingPort);

    const auto& dstMac = hdr.getDstMac();

    // Unicast znany w tabeli CAM
    if (!dstMac.isBroadcast() && !dstMac.isMulticast()) {
        const auto camIt = camTable_.find(CamKey{dstMac, vlanId});
        if (camIt != camTable_.end()) {
            const int outPortId = camIt->second.portId;
            if (outPortId == incomingPort) {
                return; // Odbiorca po tej samej stronie portu -> filtrujemy
            }
            std::cout << "[" << getName() << "] CAM HIT (" << dstMac.toString()
                      << ", VLAN " << vlanId << ") -> port " << outPortId << "\n";
            forwardToPort(ports_.at(outPortId), hdr, frame.getPayload(), vlanId);
            return;
        }
    }

    // Broadcast / Multicast / Nieznany unicast -> Flooding
    std::cout << "[" << getName() << "] FLOOD (VLAN " << vlanId
              << ", dst=" << dstMac.toString() << ") z portu " << incomingPort << "\n";

    for (const auto& [portId, outPort] : ports_) {
        if (portId != incomingPort && outPort.peer != nullptr && outPort.allowsVlan(vlanId)) {
            forwardToPort(outPort, hdr, frame.getPayload(), vlanId);
        }
    }
}

void Switch::printCamTable() const {
    std::cout << "=== Tabela CAM (" << getName() << ") ===\n";
    for (const auto& [key, entry] : camTable_) {
        std::cout << " MAC=" << key.mac.toString()
                  << " | VLAN=" << key.vlan
                  << " | Port=" << entry.portId << "\n";
    }
}

} // namespace net::devices
