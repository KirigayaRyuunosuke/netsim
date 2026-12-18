#include "core/MacAddress.hpp"
#include "devices/Host.hpp"
#include "devices/Link.hpp"
#include "devices/Switch.hpp"

#include <iostream>

int main() {
    using namespace net::core;
    using namespace net::devices;

    Host pc1("pc1", MacAddress::fromString("aa:bb:cc:dd:ee:01"));
    Host pc2("pc2", MacAddress::fromString("aa:bb:cc:dd:ee:02"));
    Host pc3("pc3", MacAddress::fromString("aa:bb:cc:dd:ee:03"));

    Switch sw1("sw1", MacAddress::fromString("00:11:22:33:44:01"), 4);

    Link::connect(pc1, 0, sw1, 1);
    Link::connect(pc2, 0, sw1, 2);
    Link::connect(pc3, 0, sw1, 3);

    // 1. pc1 wysyla broadcast -> sw1 uczy sie pc1 na porcie 1 i robi FLOOD do pc2 i pc3
    pc1.sendFrame(MacAddress::broadcast(), EtherType::ARP, {0x00, 0x01, 0x08, 0x00});
    std::cout << "\n";

    // 2. pc2 odpowiada bezposrednio do pc1 -> sw1 uczy sie pc2 i robi CAM HIT na port 1 (pc3 nic nie dostanie!)
    pc2.sendFrame(pc1.getMacAddress(), EtherType::ARP, {0x00, 0x02, 0x08, 0x00});
    std::cout << "\n";

    sw1.printCamTable();

    // 3. Test unikalnej nazwy
    try {
        Host duplicate("pc1", MacAddress::fromString("aa:bb:cc:dd:ee:99"));
    } catch (const std::exception& e) {
        std::cout << "\nZablokowano duplikat nazwy: " << e.what() << "\n";
    }

    return 0;
}
