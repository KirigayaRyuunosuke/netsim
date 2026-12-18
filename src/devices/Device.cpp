#include "devices/Device.hpp"

#include <stdexcept>
#include <utility>

namespace net::devices {

    std::unordered_set<std::string> Device::usedNames_;

    Device::Device(std::string name, net::core::MacAddress macAddress)
    : name_(std::move(name)), macAddress_(macAddress) {
        if (name_.empty()) {
            throw std::invalid_argument("Nazwa urzadzenia nie moze byc pusta");
        }
        if (!usedNames_.insert(name_).second) {
            throw std::invalid_argument("Urzadzenie o nazwie '" + name_ + "' juz istnieje");
        }
    }

    Device::~Device() {
        usedNames_.erase(name_);
    }

    const std::string& Device::getName() const {
        return name_;
    }

    const net::core::MacAddress& Device::getMacAddress() const {
        return macAddress_;
    }

    void Device::setName(const std::string& name) {
        if (name.empty()) {
            throw std::invalid_argument("Nazwa urzadzenia nie moze byc pusta");
        }
        if (name == name_) {
            return;
        }
        if (!usedNames_.insert(name).second) {
            throw std::invalid_argument("Urzadzenie o nazwie '" + name + "' juz istnieje");
        }
        usedNames_.erase(name_);
        name_ = name;
    }

} // namespace net::devices
