#ifndef SERVER_H
#define SERVER_H

#include <chrono>
#include <string>
#include <vector>
#include <boost/asio.hpp>
#include "message_handler.h"

struct ServerOptions
{
    std::string address = "127.0.0.1"; // only this computer can connect
    unsigned short port = 8081;        // 0 picks any free port
    std::chrono::milliseconds read_timeout{5000}; // to receive a whole packet
    std::string log_path = "logs/device.log";
};

class Server
{
public:
    // Starts listening. Throws if the address or port cannot be used.
    explicit Server(const ServerOptions &options);

    unsigned short port() const;

    // Waits for one client and handles it. Network errors are printed, not thrown.
    void serve_one();

    // Serves clients one after another, forever.
    void run();

private:
    using tcp = boost::asio::ip::tcp;

    void handle_client(tcp::socket &socket);

    // Collects bytes until there is a packet, an error or no time left.
    // Returns false if the client sent nothing at all.
    bool receive_packet(tcp::socket &socket, std::vector<uint8_t> &raw_bytes,
                        MessageResult &result);

    // Reads whatever arrives next, closing the socket if nothing does.
    size_t read_with_timeout(tcp::socket &socket,
                             boost::asio::mutable_buffer buffer,
                             std::chrono::steady_clock::time_point deadline,
                             boost::system::error_code &error);

    ServerOptions options_;
    boost::asio::io_context io_context_;
    tcp::acceptor acceptor_;
};

#endif
