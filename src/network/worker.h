#pragma once

#include "network/tcp_socket.h"

#include <cstdint>
#include <string>

namespace network {

std::string performWorkerHandshake(TcpSocket& socket, const std::string& group,
                                   const std::string& login);
[[noreturn]] void runWorker(const std::string& host, std::uint16_t port,
                            const std::string& group, const std::string& login);

}
