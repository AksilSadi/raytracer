#include "network/controller.h"
#include "network/worker.h"

#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

TEST_CASE("a worker and controller complete the hello welcome exchange") {
    using namespace std::chrono_literals;

    network::SocketRuntime runtime;
    network::TcpListener listener = network::TcpListener::listen(0);
    std::mutex mutex;
    std::condition_variable condition;
    bool handshakeComplete = false;
    bool releaseController = false;
    bool accepted = false;
    std::string controllerError;

    std::thread controller([&] {
        try {
            network::TcpSocket connection = listener.accept();
            accepted = network::handleHello(connection, "connection-1", 1s);
            {
                std::lock_guard<std::mutex> lock(mutex);
                handshakeComplete = true;
            }
            condition.notify_one();
            std::unique_lock<std::mutex> lock(mutex);
            condition.wait(lock, [&] { return releaseController; });
        } catch (const std::exception& error) {
            controllerError = error.what();
            {
                std::lock_guard<std::mutex> lock(mutex);
                handshakeComplete = true;
            }
            condition.notify_one();
        }
    });

    network::TcpSocket worker = network::TcpSocket::connect("127.0.0.1", listener.port());
    const std::string id = network::performWorkerHandshake(worker, "group-a", "alice");
    CHECK(id == "connection-1");
    {
        std::unique_lock<std::mutex> lock(mutex);
        condition.wait(lock, [&] { return handshakeComplete; });
        releaseController = true;
    }
    condition.notify_one();
    worker.close();
    controller.join();

    CHECK(accepted);
    CHECK(controllerError.empty());
}

TEST_CASE("the controller reads a hello fragmented across TCP writes") {
    using namespace std::chrono_literals;

    network::SocketRuntime runtime;
    network::TcpListener listener = network::TcpListener::listen(0);
    bool accepted = false;
    std::string controllerError;
    std::thread controller([&] {
        try {
            network::TcpSocket connection = listener.accept();
            accepted = network::handleHello(connection, "fragmented-connection", 1s);
        } catch (const std::exception& error) {
            controllerError = error.what();
        }
    });

    network::TcpSocket worker = network::TcpSocket::connect("127.0.0.1", listener.port());
    const std::string hello =
        R"({"type":"hello","version":1,"group":"group-a","login":"alice"})";
    const unsigned int length = static_cast<unsigned int>(hello.size());
    const unsigned char header[] = {
        static_cast<unsigned char>((length >> 24) & 0xff),
        static_cast<unsigned char>((length >> 16) & 0xff),
        static_cast<unsigned char>((length >> 8) & 0xff),
        static_cast<unsigned char>(length & 0xff),
    };
    const auto pause = [] { std::this_thread::sleep_for(10ms); };
    worker.sendAll(header, 1);
    pause();
    worker.sendAll(header + 1, 1);
    pause();
    worker.sendAll(header + 2, 2);
    pause();
    worker.sendAll(hello.data(), 7);
    pause();
    worker.sendAll(hello.data() + 7, hello.size() - 7);

    unsigned char responseHeader[4];
    worker.receiveExact(responseHeader, sizeof(responseHeader));
    const unsigned int responseLength =
        (static_cast<unsigned int>(responseHeader[0]) << 24) |
        (static_cast<unsigned int>(responseHeader[1]) << 16) |
        (static_cast<unsigned int>(responseHeader[2]) << 8) |
        static_cast<unsigned int>(responseHeader[3]);
    std::string response(responseLength, '\0');
    worker.receiveExact(response.data(), response.size());

    CHECK(response.find(R"("type":"welcome")") != std::string::npos);
    CHECK(response.find(R"("id":"fragmented-connection")") != std::string::npos);
    worker.close();
    controller.join();
    CHECK(accepted);
    CHECK(controllerError.empty());
}

TEST_CASE("the controller rejects a hello with an unsupported version") {
    using namespace std::chrono_literals;

    network::SocketRuntime runtime;
    network::TcpListener listener = network::TcpListener::listen(0);
    bool accepted = true;
    std::string controllerError;
    std::thread controller([&] {
        try {
            network::TcpSocket connection = listener.accept();
            accepted = network::handleHello(connection, "connection-2", 1s);
        } catch (const std::exception& error) {
            controllerError = error.what();
        }
    });

    network::TcpSocket worker = network::TcpSocket::connect("127.0.0.1", listener.port());
    const std::string hello =
        R"({"type":"hello","version":2,"group":"group-a","login":"alice"})";
    const unsigned int length = static_cast<unsigned int>(hello.size());
    const unsigned char header[] = {
        static_cast<unsigned char>((length >> 24) & 0xff),
        static_cast<unsigned char>((length >> 16) & 0xff),
        static_cast<unsigned char>((length >> 8) & 0xff),
        static_cast<unsigned char>(length & 0xff),
    };
    worker.sendAll(header, sizeof(header));
    worker.sendAll(hello.data(), hello.size());

    unsigned char responseHeader[4];
    worker.receiveExact(responseHeader, sizeof(responseHeader));
    const unsigned int responseLength =
        (static_cast<unsigned int>(responseHeader[0]) << 24) |
        (static_cast<unsigned int>(responseHeader[1]) << 16) |
        (static_cast<unsigned int>(responseHeader[2]) << 8) |
        static_cast<unsigned int>(responseHeader[3]);
    std::string response(responseLength, '\0');
    worker.receiveExact(response.data(), response.size());

    CHECK(response.find(R"("type":"error")") != std::string::npos);
    CHECK(response.find("unsupported version 2") != std::string::npos);
    worker.close();
    controller.join();
    CHECK_FALSE(accepted);
    CHECK(controllerError.empty());
}

TEST_CASE("the controller applies the hello receive deadline") {
    using namespace std::chrono_literals;

    network::SocketRuntime runtime;
    network::TcpListener listener = network::TcpListener::listen(0);
    bool timedOut = false;
    std::string controllerError;
    std::thread controller([&] {
        try {
            network::TcpSocket connection = listener.accept();
            network::handleHello(connection, "connection-3", 50ms);
        } catch (const network::SocketTimeout&) {
            timedOut = true;
        } catch (const std::exception& error) {
            controllerError = error.what();
        }
    });

    network::TcpSocket worker = network::TcpSocket::connect("127.0.0.1", listener.port());
    controller.join();
    CHECK(timedOut);
    CHECK(controllerError.empty());
}
