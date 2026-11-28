cmake_minimum_required(VERSION 3.28)
project(NoName)

set(CMAKE_CXX_STANDARD 20)
set(BUILD_SHARED_LIBS OFF)
set(CURL_USE_SCHANNEL ON)
set(CURL_USE_LIBPSL OFF)

include(FetchContent)

FetchContent_Declare(asio URL https://github.com/chriskohlhoff/asio/archive/refs/tags/asio-1-38-2.tar.gz)
FetchContent_Declare(crow URL https://github.com/CrowCpp/Crow/archive/refs/tags/v1.3.5.tar.gz)
FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
FetchContent_Declare(curl URL https://github.com/curl/curl/archive/refs/tags/curl-8_23_0.tar.gz EXCLUDE_FROM_ALL)

FetchContent_MakeAvailable(asio)
set(ASIO_INCLUDE_DIR ${asio_SOURCE_DIR}/include)
FetchContent_MakeAvailable(crow json curl)

add_executable(noname main.cpp src/bus_routes.cpp src/overpass_client.cpp src/route_check.cpp)
target_include_directories(noname PRIVATE include)
target_link_libraries(noname PRIVATE Crow::Crow nlohmann_json::nlohmann_json CURL::libcurl mswsock)
target_link_options(noname PRIVATE -static)
