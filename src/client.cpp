// Pretends to be three devices, each sending two readings.
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <boost/asio.hpp>
#include "../include/args.h"
#include "../include/message_handler.h"
#include "../protocol/packet.h"

using boost::asio::ip::tcp;

void send_reading(tcp::socket &socket, const Reading &reading)
{
    Packet packet;
    reading_to_packet(&reading, &packet);

    uint8_t bytes[PACKET_MAX_SIZE];
    size_t size = packet_encode(&packet, bytes, sizeof(bytes));
    boost::asio::write(socket, boost::asio::buffer(bytes, size));
}

// Waits for the server's reply and returns its code.
uint8_t receive_reply(tcp::socket &socket)
{
    PacketParser parser;
    parser_init(&parser);

    while (true)
    {
        uint8_t byte = 0;
        boost::asio::read(socket, boost::asio::buffer(&byte, 1));

        ParseResult result = parser_feed(&parser, byte);
        uint8_t code = 0;

        if (result == PARSE_PACKET_READY && reply_from_packet(&parser.packet, &code))
        {
            return code;
        }
        if (result != PARSE_IN_PROGRESS)
        {
            throw std::runtime_error("unexpected reply from the server");
        }
    }
}

std::string describe_reply(uint8_t code)
{
    switch (code)
    {
    case REPLY_OK:
        return "OK";
    case REPLY_ALERT:
        return "OK, with alerts";
    case REPLY_ERROR:
        return "packet not accepted";
    default:
        return "unknown code " + std::to_string(code);
    }
}

int main(int argc, char *argv[])
{
    std::string address = "127.0.0.1";
    unsigned short port = 8081;

    if (!parse_args(argc, argv, address, port))
    {
        std::cerr << "Usage: client [address] [port]\n";
        return 1;
    }

    try
    {
        for (int i = 0; i < 6; i++)
        {
            boost::asio::io_context io_context;
            tcp::resolver resolver(io_context);
            tcp::socket socket(io_context);
            boost::asio::connect(socket, resolver.resolve(address, std::to_string(port)));

            Reading reading = {};
            reading.device_id = static_cast<uint8_t>(i % 3 + 1);
            reading.temperature = static_cast<int16_t>(300 + i * 20); // from 30.0 C
            reading.pressure = static_cast<uint16_t>(1000 + i * 30);  // from 100.0 kPa

            send_reading(socket, reading);
            std::cout << "Sent: " << describe_reading(reading) << "\n";
            std::cout << "Server reply: " << describe_reply(receive_reply(socket))
                      << "\n" << std::endl;

            std::this_thread::sleep_for(std::chrono::seconds(2));
        }
    }
    catch (const std::exception &e)
    {
        std::cerr << "Client error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
