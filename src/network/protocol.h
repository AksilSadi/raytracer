#pragma once

#include "network/tcp_socket.h"

#include <chrono>
#include <stdexcept>
#include <string>

namespace network {

class ProtocolError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

constexpr std::uint32_t maximumMessageSize = 64U * 1024U * 1024U;

void sendMessage(TcpSocket& socket, const std::string& json);
std::string receiveMessage(TcpSocket& socket);
std::string receiveMessage(TcpSocket& socket,
                           std::chrono::steady_clock::time_point deadline);

}
