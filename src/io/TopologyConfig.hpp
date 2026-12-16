#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace net::io {

    struct PortConfig {
        int id = 0;
        std::string mode = "access"; // "access" lub "trunk"
        std::uint16_t vlan = 1;
        std::vector<std::uint16_t> allowedVlans;
    };

    struct DeviceConfig {
        std::string name;
        std::string type; // "switch", "host", "dhcp_server"
        std::string mac;

        // Opcjonalne pola specyficzne dla typow urzadzen
        std::optional<int> macAgingSec;
        std::vector<PortConfig> ports;

        bool useDhcp = false;
        std::optional<std::string> ip;
        std::optional<std::string> netmask;

        std::optional<std::string> poolStart;
        std::optional<std::string> poolEnd;
        std::optional<int> leaseTimeSec;
    };

    struct EndpointConfig {
        std::string device;
        int port = 0;
    };

    struct LinkConfig {
        EndpointConfig from;
        EndpointConfig to;
    };

    struct TopologyConfig {
        std::string networkName;
        std::vector<DeviceConfig> devices;
        std::vector<LinkConfig> links;
    };

} // namespace net::io
