#pragma once

#include "ITopologyLoader.hpp"

namespace net::io {

    class JsonTopologyLoader : public ITopologyLoader {
    public:
        TopologyConfig load(const std::string& filePath) const override;
    };

} // namespace net::io
