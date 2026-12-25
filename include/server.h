#ifndef SERVER_H
#define SERVER_H

#include <chrono>
#include <string>
#include <boost/asio.hpp>

const size_t MAX_MESSAGE_SIZE = 1024;

struct ServerOptions
{
    std::string address = "127.0.0.1"; // only this computer can connect
    unsigned short port = 8081;        // 0 picks any free port
    std::chrono::milliseconds read_timeout{5000};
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

    // Reads once, giving up after read_timeout.
    size_t read_with_timeout(tcp::socket &socket,
                             boost::asio::mutable_buffer buffer,
                             boost::system::error_code &error);

    ServerOptions options_;
    boost::asio::io_context io_context_;
    tcp::acceptor acceptor_;
};

#endif
