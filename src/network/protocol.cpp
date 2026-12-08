#include "network/protocol.h"

#include <nlohmann/json.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace {

nlohmann::json parseMessage(const std::string& data) {
    try {
        nlohmann::json message = nlohmann::json::parse(data);
        if (!message.is_object() || !message.contains("type") ||
            !message.at("type").is_string()) {
            throw network::ProtocolError("Message must be a JSON object with a string type");
        }
        return message;
    } catch (const nlohmann::json::parse_error& error) {
        throw network::ProtocolError(std::string("Invalid UTF-8 JSON message: ") + error.what());
    }
}

std::string readMessage(
    network::TcpSocket& socket,
    const std::optional<std::chrono::steady_clock::time_point>& deadline) {
    std::array<unsigned char, 4> header{};
    if (deadline) {
        socket.receiveExact(header.data(), header.size(), *deadline);
    } else {
        socket.receiveExact(header.data(), header.size());
    }
    const std::uint32_t size =
        (static_cast<std::uint32_t>(header[0]) << 24) |
        (static_cast<std::uint32_t>(header[1]) << 16) |
        (static_cast<std::uint32_t>(header[2]) << 8) |
        static_cast<std::uint32_t>(header[3]);
    if (size == 0 || size > network::maximumMessageSize) {
        throw network::ProtocolError("Message length must be between 1 and 64 MiB");
    }

    std::string data(size, '\0');
    if (deadline) {
        socket.receiveExact(data.data(), data.size(), *deadline);
    } else {
        socket.receiveExact(data.data(), data.size());
    }
    parseMessage(data);
    return data;
}

}

namespace network {

void sendMessage(TcpSocket& socket, const std::string& json) {
    parseMessage(json);
    if (json.empty() || json.size() > maximumMessageSize) {
        throw ProtocolError("Message length must be between 1 and 64 MiB");
    }
    const std::uint32_t size = static_cast<std::uint32_t>(json.size());
    const std::array<unsigned char, 4> header = {
        static_cast<unsigned char>((size >> 24) & 0xff),
        static_cast<unsigned char>((size >> 16) & 0xff),
        static_cast<unsigned char>((size >> 8) & 0xff),
        static_cast<unsigned char>(size & 0xff),
    };
    socket.sendAll(header.data(), header.size());
    socket.sendAll(json.data(), json.size());
}

std::string receiveMessage(TcpSocket& socket) {
    return readMessage(socket, std::nullopt);
}

std::string receiveMessage(TcpSocket& socket,
                           std::chrono::steady_clock::time_point deadline) {
    return readMessage(socket, deadline);
}

}
