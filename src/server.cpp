#include "../include/server.h"
#include "../include/logger.h"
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

    std::vector<uint8_t> raw_bytes;
    MessageResult result;

    if (!receive_packet(socket, raw_bytes, result))
    {
        std::cout << "Client sent nothing.\n";
        return;
    }

    std::cout << "Received: " << to_hex(raw_bytes) << "\n";

    if (result.valid)
    {
        std::cout << "Reading: " << describe_reading(result.reading) << "\n";
    }
    else
    {
        std::cout << "ERROR: " << result.error << "\n";
    }

    for (const std::string &alert : result.alerts)
    {
        std::cout << "WARNING: " << alert << "!\n";
    }

    if (!write_log(options_.log_path, raw_bytes, result))
    {
        std::cerr << "Could not write to " << options_.log_path << "\n";
    }

    // The socket is already closed if the client ran out of time.
    if (socket.is_open())
    {
        Packet reply;
        reply_to_packet(result.reply, &reply);

        uint8_t bytes[PACKET_MAX_SIZE];
        size_t size = packet_encode(&reply, bytes, sizeof(bytes));
        asio::write(socket, asio::buffer(bytes, size));
    }
}

bool Server::receive_packet(tcp::socket &socket, std::vector<uint8_t> &raw_bytes,
                            MessageResult &result)
{
    // One deadline for the whole packet, so that a client cannot hold the
    // server up by sending a byte now and then.
    auto deadline = std::chrono::steady_clock::now() + options_.read_timeout;

    PacketParser parser;
    parser_init(&parser);

    // TCP may deliver a packet in several pieces, so keep reading.
    while (true)
    {
        std::array<uint8_t, 1024> buffer;
        boost::system::error_code error;
        size_t length = read_with_timeout(socket, asio::buffer(buffer), deadline, error);

        if (error == asio::error::eof || error == asio::error::timed_out)
        {
            result = reject("incomplete packet");
            return !raw_bytes.empty();
        }
        if (error)
        {
            throw boost::system::system_error(error);
        }

        for (size_t i = 0; i < length; i++)
        {
            raw_bytes.push_back(buffer[i]);

            ParseResult parsed = parser_feed(&parser, buffer[i]);
            if (parsed == PARSE_PACKET_READY)
            {
                result = handle_packet(parser.packet);
                return true;
            }
            if (parsed == PARSE_ERROR)
            {
                result = reject("damaged packet");
                return true;
            }
            if (raw_bytes.size() >= PACKET_MAX_SIZE)
            {
                result = reject("no packet found");
                return true;
            }
        }
    }
}

size_t Server::read_with_timeout(tcp::socket &socket,
                                 asio::mutable_buffer buffer,
                                 std::chrono::steady_clock::time_point deadline,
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
    io_context_.run_until(deadline);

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
