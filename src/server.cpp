#include "../include/server.h"
#include "../include/logger.h"
#include "../include/message_handler.h"
#include <array>
#include <iostream>
#include <thread>

namespace asio = boost::asio;

Server::Server(const ServerOptions &options)
    : options_(options), acceptor_(io_context_)
{
    tcp::endpoint endpoint(asio::ip::make_address(options.address), options.port);
    acceptor_.open(endpoint.protocol());

#ifndef _WIN32
    // Lets the server restart straight away on Linux and macOS. On Windows this
    // option would let two servers share the port, so it is left off there.
    acceptor_.set_option(tcp::acceptor::reuse_address(true));
#endif

    acceptor_.bind(endpoint);
    acceptor_.listen();
}

unsigned short Server::port() const
{
    return acceptor_.local_endpoint().port();
}

void Server::run()
{
    while (true)
    {
        serve_one();
    }
}

void Server::serve_one()
{
    tcp::socket socket(io_context_);
    boost::system::error_code error;
    acceptor_.accept(socket, error);

    if (error)
    {
        std::cerr << "Accept failed: " << error.message() << "\n";
        // Avoid a busy loop if accept keeps failing.
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        return;
    }

    // A problem with one client must not stop the server.
    try
    {
        handle_client(socket);
    }
    catch (const std::exception &e)
    {
        std::cerr << "Client error: " << e.what() << "\n";
    }

    std::cout << "----------------------------------------" << std::endl;
}

void Server::handle_client(tcp::socket &socket)
{
    std::cout << "Client connected: " << socket.remote_endpoint() << "\n";

    // Larger than the limit, so that messages over the limit can be noticed.
    std::array<char, 4 * MAX_MESSAGE_SIZE> buffer;
    boost::system::error_code error;
    size_t length = read_with_timeout(socket, asio::buffer(buffer), error);

    if (error == asio::error::timed_out)
    {
        std::cout << "Client sent nothing in time, disconnecting.\n";
        return;
    }
    if (error == asio::error::eof)
    {
        std::cout << "Client disconnected without sending a message.\n";
        return;
    }
    if (error)
    {
        throw boost::system::system_error(error);
    }

    std::string message(buffer.data(), length);
    MessageResult result;

    if (length > MAX_MESSAGE_SIZE)
    {
        message.resize(MAX_MESSAGE_SIZE);
        result.error = "message too long";
        result.response = "ERROR: message too long\n";
    }
    else
    {
        result = handle_message(message);
    }

    std::cout << "Received: " << escape_unprintable(message) << "\n";

    if (result.valid)
    {
        std::cout << "Parsed Data:\n"
                  << "  DEVICE   = " << escape_unprintable(result.data["DEVICE"]) << "\n"
                  << "  TEMP     = " << result.data["TEMP"] << "\n"
                  << "  PRESSURE = " << result.data["PRESSURE"] << "\n"
                  << "  STATUS   = " << escape_unprintable(result.data["STATUS"]) << "\n";
    }
    else
    {
        std::cout << "ERROR: " << result.error << "\n";
    }

    for (const std::string &alert : result.alerts)
    {
        std::cout << "WARNING: " << alert << "!\n";
    }

    if (!write_log(options_.log_path, message, result))
    {
        std::cerr << "Could not write to " << options_.log_path << "\n";
    }

    asio::write(socket, asio::buffer(result.response));
}

size_t Server::read_with_timeout(tcp::socket &socket,
                                 asio::mutable_buffer buffer,
                                 boost::system::error_code &error)
{
    size_t length = 0;

    socket.async_read_some(buffer,
                           [&](const boost::system::error_code &read_error, size_t bytes)
                           {
                               error = read_error;
                               length = bytes;
                           });

    io_context_.restart();
    io_context_.run_for(options_.read_timeout);

    if (!io_context_.stopped())
    {
        // Still waiting: cancel the read and let its handler finish, because
        // the handler uses this function's local variables.
        boost::system::error_code ignored;
        socket.close(ignored);
        io_context_.run();
        error = asio::error::timed_out;
        length = 0;
    }

    return length;
}
