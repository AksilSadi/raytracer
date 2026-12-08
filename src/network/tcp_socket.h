#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using NativeSocket = SOCKET;
#else
using NativeSocket = int;
#endif

namespace network {

class SocketError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ConnectionClosed : public SocketError {
public:
    using SocketError::SocketError;
};

class SocketTimeout : public SocketError {
public:
    using SocketError::SocketError;
};

class SocketRuntime {
public:
    SocketRuntime();
    ~SocketRuntime();

    SocketRuntime(const SocketRuntime&) = delete;
    SocketRuntime& operator=(const SocketRuntime&) = delete;
};

class TcpSocket {
public:
    TcpSocket() noexcept;
    ~TcpSocket();

    TcpSocket(TcpSocket&& other) noexcept;
    TcpSocket& operator=(TcpSocket&& other) noexcept;

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    static TcpSocket connect(const std::string& host, std::uint16_t port);

    void sendAll(const void* data, std::size_t size);
    void receiveExact(void* data, std::size_t size);
    void receiveExact(void* data, std::size_t size,
                      std::chrono::steady_clock::time_point deadline);
    void close() noexcept;

private:
    explicit TcpSocket(NativeSocket socket) noexcept;
    void waitUntilReadable(std::chrono::steady_clock::time_point deadline) const;

    NativeSocket _socket;

    friend class TcpListener;
};

class TcpListener {
public:
    static TcpListener listen(std::uint16_t port);

    TcpSocket accept() const;
    std::uint16_t port() const;

private:
    explicit TcpListener(TcpSocket socket);

    TcpSocket _socket;
};

}
