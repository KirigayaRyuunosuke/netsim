#pragma once

#include "io/TopologyConfig.hpp"

#include <string>

namespace net::io {

    class ITopologyLoader {
    public:
        virtual ~ITopologyLoader() = default;
        virtual TopologyConfig load(const std::string& source) const = 0;
    };

} // namespace net::io
