#include "network/controller.h"

#include "network/protocol.h"

#include <nlohmann/json.hpp>

#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

namespace {

using Json = nlohmann::json;

std::string helloError(const Json& message) {
    if (!message.contains("version") ||
        (!message.at("version").is_number_integer() &&
         !message.at("version").is_number_unsigned())) {
        return "version must be integer 1";
    }
    if (message.at("version") != 1) {
        return "unsupported version " + message.at("version").dump();
    }
    if (!message.contains("group") || !message.at("group").is_string() ||
        message.at("group").get<std::string>().empty()) {
        return "group must be a non-empty string";
    }
    if (!message.contains("login") || !message.at("login").is_string() ||
        message.at("login").get<std::string>().empty()) {
        return "login must be a non-empty string";
    }
    return {};
}

void logLine(const std::string& line) {
    static std::mutex outputMutex;
    std::lock_guard<std::mutex> lock(outputMutex);
    std::cout << line << std::endl;
}

void serveConnection(network::TcpSocket socket, const std::string& id,
                     std::chrono::steady_clock::time_point helloDeadline) {
    try {
        if (!network::handleHelloUntil(socket, id, helloDeadline)) {
            return;
        }
        logLine("worker welcomed with id " + id);
        while (true) {
            const Json message = Json::parse(network::receiveMessage(socket));
            if (message.at("type") == "error") {
                throw network::ProtocolError("Worker sent an unexpected error message");
            }
            throw network::ProtocolError("Unexpected worker message after hello");
        }
    } catch (const network::ConnectionClosed&) {
        logLine("worker connection " + id + " closed");
    } catch (const network::SocketTimeout& error) {
        logLine("worker connection " + id + " timed out: " + error.what());
    } catch (const std::exception& error) {
        logLine("worker connection " + id + " failed: " + error.what());
    }
}

}

namespace network {

bool handleHello(TcpSocket& socket, const std::string& id, std::chrono::milliseconds timeout) {
    return handleHelloUntil(socket, id, std::chrono::steady_clock::now() + timeout);
}

bool handleHelloUntil(TcpSocket& socket, const std::string& id,
                      std::chrono::steady_clock::time_point deadline) {
    if (id.empty()) {
        throw std::invalid_argument("Connection id must not be empty");
    }
    const Json hello = Json::parse(receiveMessage(socket, deadline));
    if (hello.at("type") != "hello") {
        throw ProtocolError("Expected hello as the first worker message");
    }

    const std::string reason = helloError(hello);
    if (!reason.empty()) {
        sendMessage(socket, Json{{"type", "error"}, {"reason", reason}}.dump());
        return false;
    }

    sendMessage(socket, Json{{"type", "welcome"}, {"id", id}}.dump());
    return true;
}

[[noreturn]] void runController(std::uint16_t port) {
    SocketRuntime runtime;
    TcpListener listener = TcpListener::listen(port);
    logLine("controller listening on 0.0.0.0:" + std::to_string(listener.port()));
    std::atomic<std::uint64_t> nextId{1};
    while (true) {
        TcpSocket client = listener.accept();
        const auto helloDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        const std::string id = std::to_string(nextId.fetch_add(1));
        std::thread(serveConnection, std::move(client), id, helloDeadline).detach();
    }
}

}
