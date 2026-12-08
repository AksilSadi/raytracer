#pragma once

#include "network/tcp_socket.h"

#include <chrono>
#include <cstdint>
#include <string>

namespace network {

bool handleHello(TcpSocket& socket, const std::string& id,
                 std::chrono::milliseconds timeout = std::chrono::seconds(10));
bool handleHelloUntil(TcpSocket& socket, const std::string& id,
                      std::chrono::steady_clock::time_point deadline);
[[noreturn]] void runController(std::uint16_t port);

}
