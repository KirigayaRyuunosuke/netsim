cmake_minimum_required(VERSION 3.16)
project(NetSim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/archive/v3.12.0/json-3.12.0.tar.gz
)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(netsim
    main.cpp
    src/core/FrameHeader.cpp
    src/core/MacAddress.cpp
    src/core/EthernetHeader.cpp
    src/core/EthernetFrame.cpp
    src/devices/Device.cpp
    src/io/JsonTopologyLoader.cpp
    src/devices/Host.cpp
    src/devices/Switch.cpp
    src/core/IpAddress.cpp
    src/protocols/ArpPacket.cpp
)

target_include_directories(netsim PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_options(netsim PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(netsim PRIVATE nlohmann_json::nlohmann_json)
