#include "devices/Device.hpp"

#include <utility>

namespace net::devices {

    Device::Device(std::string name, net::core::MacAddress macAddress)
    : name_(std::move(name)), macAddress_(macAddress) {}

    Device::~Device() = default;

    const std::string& Device::getName() const {
        return name_;
    }

    const net::core::MacAddress& Device::getMacAddress() const {
        return macAddress_;
    }

    void Device::setName(const std::string& name) {
        name_ = name;
    }

} // namespace net::devices
