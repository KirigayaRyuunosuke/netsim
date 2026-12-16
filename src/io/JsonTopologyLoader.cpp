#include "io/JsonTopologyLoader.hpp"

#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace net::io {

    using json = nlohmann::json;

    TopologyConfig JsonTopologyLoader::load(const std::string& filePath) const {
        std::ifstream file(filePath);
        if (!file.is_open()) {
            throw std::runtime_error("Nie mozna otworzyc pliku topologii: " + filePath);
        }

        json root;
        file >> root;

        TopologyConfig config;
        config.networkName = root.value("network_name", "UnnamedNetwork");

        if (!root.contains("devices") || !root.at("devices").is_array()) {
            throw std::runtime_error("Brak tablicy 'devices' w pliku topologii");
        }

        for (const auto& devJson : root.at("devices")) {
            DeviceConfig dev;
            dev.name = devJson.at("name").get<std::string>();
            dev.type = devJson.at("type").get<std::string>();
            dev.mac = devJson.at("mac").get<std::string>();

            if (devJson.contains("mac_aging_sec")) {
                dev.macAgingSec = devJson.at("mac_aging_sec").get<int>();
            }

            if (devJson.contains("ports") && devJson.at("ports").is_array()) {
                for (const auto& portJson : devJson.at("ports")) {
                    PortConfig port;
                    port.id = portJson.at("id").get<int>();
                    port.mode = portJson.value("mode", "access");
                    port.vlan = portJson.value("vlan", static_cast<std::uint16_t>(1));
                    if (portJson.contains("allowed_vlans")) {
                        port.allowedVlans = portJson.at("allowed_vlans").get<std::vector<std::uint16_t>>();
                    }
                    dev.ports.push_back(std::move(port));
                }
            }

            dev.useDhcp = devJson.value("use_dhcp", false);
            if (devJson.contains("ip")) dev.ip = devJson.at("ip").get<std::string>();
            if (devJson.contains("netmask")) dev.netmask = devJson.at("netmask").get<std::string>();
            if (devJson.contains("pool_start")) dev.poolStart = devJson.at("pool_start").get<std::string>();
            if (devJson.contains("pool_end")) dev.poolEnd = devJson.at("pool_end").get<std::string>();
            if (devJson.contains("lease_time_sec")) dev.leaseTimeSec = devJson.at("lease_time_sec").get<int>();

            config.devices.push_back(std::move(dev));
        }

        if (root.contains("links") && root.at("links").is_array()) {
            for (const auto& linkJson : root.at("links")) {
                LinkConfig link;
                link.from.device = linkJson.at("from").at("device").get<std::string>();
                link.from.port = linkJson.at("from").at("port").get<int>();
                link.to.device = linkJson.at("to").at("device").get<std::string>();
                link.to.port = linkJson.at("to").at("port").get<int>();
                config.links.push_back(std::move(link));
            }
        }

        return config;
    }

} // namespace net::io
