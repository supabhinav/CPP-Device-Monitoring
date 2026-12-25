// Starts a real server on a free port and connects to it over TCP.
#include "../include/server.h"
#include "check.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

using boost::asio::ip::tcp;

const std::string GOOD_MESSAGE = "DEVICE:s1;TEMP:30;PRESSURE:100;STATUS:OK";

tcp::socket connect_to(Server &server, boost::asio::io_context &io_context)
{
    tcp::socket socket(io_context);
    socket.connect({boost::asio::ip::make_address("127.0.0.1"), server.port()});
    return socket;
}

// Sends one message and returns the server's reply.
std::string send_message(Server &server, const std::string &message)
{
    std::thread server_thread([&] { server.serve_one(); });
    boost::asio::io_context io_context;
    tcp::socket socket = connect_to(server, io_context);
    boost::asio::write(socket, boost::asio::buffer(message));

    std::string reply;
    boost::system::error_code error;
    boost::asio::read(socket, boost::asio::dynamic_buffer(reply), error);
    server_thread.join();
    return reply;
}

std::string read_file(const std::filesystem::path &path)
{
    std::ifstream file(path);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

int main()
{
    // The folder does not exist yet: the server should create it.
    std::filesystem::path folder = "test_server_logs";
    std::filesystem::remove_all(folder);

    ServerOptions options;
    options.port = 0;
    options.read_timeout = std::chrono::milliseconds(300);
    options.log_path = (folder / "device.log").string();
    Server server(options);

    CHECK(send_message(server, GOOD_MESSAGE) == "ACK: data received\n");
    CHECK(send_message(server, "TEMP:1") == "ERROR: malformed device message\n");
    CHECK(send_message(server, std::string(1500, 'A')) == "ERROR: message too long\n");

    // Client connects and closes without sending anything.
    {
        boost::asio::io_context io_context;
        connect_to(server, io_context).close();
        server.serve_one();
    }
    CHECK(send_message(server, GOOD_MESSAGE) == "ACK: data received\n");

    // Client drops the connection abruptly (TCP reset).
    {
        boost::asio::io_context io_context;
        tcp::socket socket = connect_to(server, io_context);
        socket.set_option(boost::asio::socket_base::linger(true, 0));
        socket.close();
        server.serve_one();
    }
    CHECK(send_message(server, GOOD_MESSAGE) == "ACK: data received\n");

    // Client connects and stays silent: the server gives up on it.
    {
        boost::asio::io_context io_context;
        tcp::socket socket = connect_to(server, io_context);
        auto start = std::chrono::steady_clock::now();
        server.serve_one();
        auto waited = std::chrono::steady_clock::now() - start;
        CHECK(waited >= std::chrono::milliseconds(200));
        CHECK(waited < std::chrono::seconds(5));
    }
    CHECK(send_message(server, GOOD_MESSAGE) == "ACK: data received\n");

    // A line break inside a message must not create a fake log line.
    send_message(server, "DEVICE:s1\n[FAKE];TEMP:40;PRESSURE:1;STATUS:OK");

    std::string log = read_file(folder / "device.log");
    CHECK(log.find("RAW: " + GOOD_MESSAGE) != std::string::npos);
    CHECK(log.find("REJECTED -> malformed device message") != std::string::npos);
    CHECK(log.find("REJECTED -> message too long") != std::string::npos);
    CHECK(log.find("ALERT -> High temperature detected") != std::string::npos);
    CHECK(log.find("s1\\x0A[FAKE]") != std::string::npos);
    CHECK(log.find("\n[FAKE]") == std::string::npos);

    std::filesystem::remove_all(folder);
    return finish_tests("server");
}
