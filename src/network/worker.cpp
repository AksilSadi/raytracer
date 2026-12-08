#include "network/worker.h"

#include "network/protocol.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <iostream>
#include <string>
#include <thread>

namespace {

using Json = nlohmann::json;

std::string requiredString(const Json& message, const char* field) {
    if (!message.contains(field) || !message.at(field).is_string() ||
        message.at(field).get<std::string>().empty()) {
        throw network::ProtocolError(std::string("Controller response has no non-empty ") + field);
    }
    return message.at(field).get<std::string>();
}

}

namespace network {

std::string performWorkerHandshake(TcpSocket& socket, const std::string& group,
                                   const std::string& login) {
    if (group.empty() || login.empty()) {
        throw std::invalid_argument("Worker group and login must not be empty");
    }
    const Json hello = {
        {"type", "hello"},
        {"version", 1},
        {"group", group},
        {"login", login},
    };
    sendMessage(socket, hello.dump());

    const Json response = Json::parse(receiveMessage(socket));
    const std::string type = requiredString(response, "type");
    if (type == "error") {
        throw SocketError("Controller rejected hello: " + requiredString(response, "reason"));
    }
    if (type != "welcome") {
        throw ProtocolError("Expected welcome after hello, received " + type);
    }
    return requiredString(response, "id");
}

[[noreturn]] void runWorker(const std::string& host, std::uint16_t port,
                            const std::string& group, const std::string& login) {
    if (group.empty() || login.empty()) {
        throw std::invalid_argument("Worker group and login must not be empty");
    }

    SocketRuntime runtime;
    while (true) {
        try {
            TcpSocket socket = TcpSocket::connect(host, port);
            const std::string id = performWorkerHandshake(socket, group, login);
            std::cout << "worker welcomed with id " << id << std::endl;
            while (true) {
                const Json message = Json::parse(receiveMessage(socket));
                if (message.at("type") == "error") {
                    throw SocketError("Controller error: " + requiredString(message, "reason"));
                }
                throw ProtocolError("Unexpected controller message after welcome");
            }
        } catch (const std::exception& error) {
            std::cerr << "worker connection failed: " << error.what() << std::endl;
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

}
