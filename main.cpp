#include "core/IpAddress.hpp"
#include "core/MacAddress.hpp"
#include "devices/Host.hpp"
#include "devices/Link.hpp"
#include "devices/Switch.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        using namespace net::core;
        using namespace net::devices;

        const auto mask = IpAddress::fromString("255.255.255.0");

        Host pc1("pc1", MacAddress::fromString("aa:bb:cc:dd:ee:01"));
        pc1.setIpConfig(IpAddress::fromString("192.168.10.10"), mask);

        Host pc2("pc2", MacAddress::fromString("aa:bb:cc:dd:ee:02"));
        pc2.setIpConfig(IpAddress::fromString("192.168.10.20"), mask);

        Host pc3("pc3", MacAddress::fromString("aa:bb:cc:dd:ee:03"));
        pc3.setIpConfig(IpAddress::fromString("192.168.10.30"), mask);

        Switch sw1("sw1", MacAddress::fromString("00:11:22:33:44:01"), 4);

        Link::connect(pc1, 0, sw1, 1);
        Link::connect(pc2, 0, sw1, 2);
        Link::connect(pc3, 0, sw1, 3);

        std::cout << "--- Krok 1: pc1 pyta o MAC dla " << pc2.getIpAddress().toString() << " ---\n";
        const auto mac1 = pc1.resolveArp(pc2.getIpAddress());
        if (mac1.has_value()) {
            std::cout << "Rozwiazano z sieci: " << mac1->toString() << "\n\n";
        } else {
            std::cout << "Nie udalo sie rozwiazac adresu ARP!\n\n";
        }

        std::cout << "--- Krok 2: Ponowne zapytanie (powinno pojsc z ARP Cache bez ramek) ---\n";
        const auto mac2 = pc1.resolveArp(pc2.getIpAddress());
        if (mac2.has_value()) {
            std::cout << "Rozwiazano z cache: " << mac2->toString() << "\n\n";
        }

        pc1.printArpCache();
        std::cout << "\n";
        pc2.printArpCache();
        std::cout << "\n";
        sw1.printCamTable();

    } catch (const std::exception& e) {
        std::cerr << "Blad krytyczny: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
