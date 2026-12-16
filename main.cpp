#include "io/JsonTopologyLoader.hpp"

#include <iostream>

int main() {
    net::io::JsonTopologyLoader loader;
    const auto topology = loader.load("config/topology.json");

    std::cout << "Siec: " << topology.networkName << "\n";
    std::cout << "Urzadzenia (" << topology.devices.size() << "):\n";
    for (const auto& dev : topology.devices) {
        std::cout << " - " << dev.name << " [" << dev.type << "] MAC=" << dev.mac
        << " (porty=" << dev.ports.size() << ")\n";
    }

    std::cout << "Polaczenia (" << topology.links.size() << "):\n";
    for (const auto& link : topology.links) {
        std::cout << " - " << link.from.device << ":" << link.from.port
        << " <--> " << link.to.device << ":" << link.to.port << "\n";
    }

    return 0;
}
