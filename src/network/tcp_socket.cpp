#include "network/tcp_socket.h"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <limits>
#include <memory>
#include <string>

#ifndef _WIN32
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace {

#ifdef _WIN32
using SocketAddressLength = int;
#else
using SocketAddressLength = socklen_t;
#endif

bool isValidSocket(NativeSocket socket) {
#ifdef _WIN32
    return socket != INVALID_SOCKET;
#else
    return socket >= 0;
#endif
}

void closeNativeSocket(NativeSocket socket) {
    if (!isValidSocket(socket)) {
        return;
    }
#ifdef _WIN32
    closesocket(socket);
#else
    close(socket);
#endif
}

std::string socketErrorMessage(const std::string& operation) {
#ifdef _WIN32
    return operation + " failed with socket error " + std::to_string(WSAGetLastError());
#else
    return operation + " failed: " + std::strerror(errno);
#endif
}

bool wasInterrupted() {
#ifdef _WIN32
    return WSAGetLastError() == WSAEINTR;
#else
    return errno == EINTR;
#endif
}

void disableSigPipe(NativeSocket socket) {
#if defined(SO_NOSIGPIPE)
    int enabled = 1;
    if (setsockopt(socket, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled)) != 0) {
        throw SocketError(socketErrorMessage("Disabling SIGPIPE for TCP socket"));
    }
#else
    (void)socket;
#endif
}

}

namespace network {

SocketRuntime::SocketRuntime() {
#ifdef _WIN32
    WSADATA data;
    const int result = WSAStartup(MAKEWORD(2, 2), &data);
    if (result != 0) {
        throw SocketError("WSAStartup failed with socket error " + std::to_string(result));
    }
#endif
}

SocketRuntime::~SocketRuntime() {
#ifdef _WIN32
    WSACleanup();
#endif
}

TcpSocket::TcpSocket() noexcept
#ifdef _WIN32
    : _socket(INVALID_SOCKET) {}
#else
    : _socket(-1) {}
#endif

TcpSocket::TcpSocket(NativeSocket socket) noexcept : _socket(socket) {}

TcpSocket::~TcpSocket() {
    close();
}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept : _socket(other._socket) {
#ifdef _WIN32
    other._socket = INVALID_SOCKET;
#else
    other._socket = -1;
#endif
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept {
    if (this != &other) {
        close();
        _socket = other._socket;
#ifdef _WIN32
        other._socket = INVALID_SOCKET;
#else
        other._socket = -1;
#endif
    }
    return *this;
}

TcpSocket TcpSocket::connect(const std::string& host, std::uint16_t port) {
    if (host.empty() || port == 0) {
        throw SocketError("Controller host and port must be provided");
    }

    const std::string service = std::to_string(port);
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    addrinfo* addresses = nullptr;
    const int lookup = getaddrinfo(host.c_str(), service.c_str(), &hints, &addresses);
    if (lookup != 0) {
#ifdef _WIN32
        throw SocketError("Could not resolve controller host: " + host);
#else
        throw SocketError("Could not resolve controller host: " +
                          std::string(gai_strerror(lookup)));
#endif
    }

    NativeSocket connectedSocket;
#ifdef _WIN32
    connectedSocket = INVALID_SOCKET;
#else
    connectedSocket = -1;
#endif
    for (addrinfo* address = addresses; address != nullptr; address = address->ai_next) {
        const NativeSocket candidate =
            socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (!isValidSocket(candidate)) {
            continue;
        }
        try {
            disableSigPipe(candidate);
        } catch (const SocketError&) {
            closeNativeSocket(candidate);
            freeaddrinfo(addresses);
            throw;
        }
        if (::connect(candidate, address->ai_addr,
                      static_cast<SocketAddressLength>(address->ai_addrlen)) == 0) {
            connectedSocket = candidate;
            break;
        }
        closeNativeSocket(candidate);
    }
    freeaddrinfo(addresses);
    if (!isValidSocket(connectedSocket)) {
        throw SocketError(socketErrorMessage("Connecting to controller"));
    }
    return TcpSocket(connectedSocket);
}

void TcpSocket::sendAll(const void* data, std::size_t size) {
    const char* bytes = static_cast<const char*>(data);
    std::size_t sent = 0;
    while (sent < size) {
        const std::size_t remaining = size - sent;
#ifdef _WIN32
        const int count = static_cast<int>(
            std::min(remaining, static_cast<std::size_t>(std::numeric_limits<int>::max())));
        const int result = send(_socket, bytes + sent, count, 0);
#else
        const std::size_t count =
            std::min(remaining, static_cast<std::size_t>(std::numeric_limits<ssize_t>::max()));
#ifdef MSG_NOSIGNAL
        const ssize_t result = send(_socket, bytes + sent, count, MSG_NOSIGNAL);
#else
        const ssize_t result = send(_socket, bytes + sent, count, 0);
#endif
#endif
        if (result < 0) {
            if (wasInterrupted()) {
                continue;
            }
            throw SocketError(socketErrorMessage("Sending TCP data"));
        }
        if (result == 0) {
            throw ConnectionClosed("Connection closed while sending TCP data");
        }
        sent += static_cast<std::size_t>(result);
    }
}

void TcpSocket::receiveExact(void* data, std::size_t size) {
    char* bytes = static_cast<char*>(data);
    std::size_t received = 0;
    while (received < size) {
#ifdef _WIN32
        const int count = static_cast<int>(
            std::min(size - received, static_cast<std::size_t>(std::numeric_limits<int>::max())));
        const int result = recv(_socket, bytes + received, count, 0);
#else
        const std::size_t count = std::min(
            size - received, static_cast<std::size_t>(std::numeric_limits<ssize_t>::max()));
        const ssize_t result = recv(_socket, bytes + received, count, 0);
#endif
        if (result < 0) {
            if (wasInterrupted()) {
                continue;
            }
            throw SocketError(socketErrorMessage("Receiving TCP data"));
        }
        if (result == 0) {
            throw ConnectionClosed("Connection closed while receiving TCP data");
        }
        received += static_cast<std::size_t>(result);
    }
}

void TcpSocket::receiveExact(void* data, std::size_t size,
                             std::chrono::steady_clock::time_point deadline) {
    char* bytes = static_cast<char*>(data);
    std::size_t received = 0;
    while (received < size) {
        waitUntilReadable(deadline);
#ifdef _WIN32
        const int count = static_cast<int>(
            std::min(size - received, static_cast<std::size_t>(std::numeric_limits<int>::max())));
        const int result = recv(_socket, bytes + received, count, 0);
#else
        const std::size_t count = std::min(
            size - received, static_cast<std::size_t>(std::numeric_limits<ssize_t>::max()));
        const ssize_t result = recv(_socket, bytes + received, count, 0);
#endif
        if (result < 0) {
            if (wasInterrupted()) {
                continue;
            }
            throw SocketError(socketErrorMessage("Receiving TCP data"));
        }
        if (result == 0) {
            throw ConnectionClosed("Connection closed while receiving TCP data");
        }
        received += static_cast<std::size_t>(result);
    }
}

void TcpSocket::waitUntilReadable(std::chrono::steady_clock::time_point deadline) const {
    while (true) {
        const auto remaining = deadline - std::chrono::steady_clock::now();
        if (remaining <= std::chrono::steady_clock::duration::zero()) {
            throw SocketTimeout("Timed out receiving TCP data");
        }

        const auto microseconds =
            std::chrono::duration_cast<std::chrono::microseconds>(remaining);
        timeval timeout{};
        timeout.tv_sec = static_cast<long>(microseconds.count() / 1000000);
        timeout.tv_usec = static_cast<long>(microseconds.count() % 1000000);
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(_socket, &readable);
#ifdef _WIN32
        const int result = select(0, &readable, nullptr, nullptr, &timeout);
#else
        const int result = select(_socket + 1, &readable, nullptr, nullptr, &timeout);
#endif
        if (result > 0) {
            return;
        }
        if (result == 0) {
            throw SocketTimeout("Timed out receiving TCP data");
        }
        if (!wasInterrupted()) {
            throw SocketError(socketErrorMessage("Waiting for TCP data"));
        }
    }
}

void TcpSocket::close() noexcept {
    if (isValidSocket(_socket)) {
        closeNativeSocket(_socket);
#ifdef _WIN32
        _socket = INVALID_SOCKET;
#else
        _socket = -1;
#endif
    }
}

TcpListener::TcpListener(TcpSocket socket) : _socket(std::move(socket)) {}

TcpListener TcpListener::listen(std::uint16_t port) {
    const std::string service = std::to_string(port);
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;
    addrinfo* addresses = nullptr;
    const int lookup = getaddrinfo(nullptr, service.c_str(), &hints, &addresses);
    if (lookup != 0) {
#ifdef _WIN32
        throw SocketError("Could not resolve controller listen address");
#else
        throw SocketError("Could not resolve controller listen address: " +
                          std::string(gai_strerror(lookup)));
#endif
    }

    NativeSocket listenSocket;
#ifdef _WIN32
    listenSocket = INVALID_SOCKET;
#else
    listenSocket = -1;
#endif
    for (addrinfo* address = addresses; address != nullptr; address = address->ai_next) {
        const NativeSocket candidate =
            socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (!isValidSocket(candidate)) {
            continue;
        }
        try {
            disableSigPipe(candidate);
        } catch (const SocketError&) {
            closeNativeSocket(candidate);
            freeaddrinfo(addresses);
            throw;
        }
        int reuseAddress = 1;
#ifdef _WIN32
        const int optionSize = sizeof(reuseAddress);
#else
        const socklen_t optionSize = sizeof(reuseAddress);
#endif
        setsockopt(candidate, SOL_SOCKET, SO_REUSEADDR,
                   reinterpret_cast<const char*>(&reuseAddress), optionSize);
        if (bind(candidate, address->ai_addr,
                 static_cast<SocketAddressLength>(address->ai_addrlen)) == 0 &&
            ::listen(candidate, SOMAXCONN) == 0) {
            listenSocket = candidate;
            break;
        }
        closeNativeSocket(candidate);
    }
    freeaddrinfo(addresses);
    if (!isValidSocket(listenSocket)) {
        throw SocketError(socketErrorMessage("Listening for workers"));
    }
    return TcpListener(TcpSocket(listenSocket));
}

TcpSocket TcpListener::accept() const {
    while (true) {
        const NativeSocket accepted = ::accept(_socket._socket, nullptr, nullptr);
        if (isValidSocket(accepted)) {
            try {
                disableSigPipe(accepted);
            } catch (const SocketError&) {
                closeNativeSocket(accepted);
                throw;
            }
            return TcpSocket(accepted);
        }
        if (!wasInterrupted()) {
            throw SocketError(socketErrorMessage("Accepting worker connection"));
        }
    }
}

std::uint16_t TcpListener::port() const {
    sockaddr_in address{};
#ifdef _WIN32
    int size = sizeof(address);
#else
    socklen_t size = sizeof(address);
#endif
    if (getsockname(_socket._socket, reinterpret_cast<sockaddr*>(&address), &size) != 0) {
        throw SocketError(socketErrorMessage("Reading controller port"));
    }
    return ntohs(address.sin_port);
}

}
