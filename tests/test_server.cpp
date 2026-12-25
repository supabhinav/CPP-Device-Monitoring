// Starts a real server on a free port and connects to it over TCP.
#include "../include/logger.h"
#include "../include/server.h"
#include "check.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>
#include <vector>

using boost::asio::ip::tcp;
using Bytes = std::vector<uint8_t>;
using std::chrono::milliseconds;

const int NO_REPLY = -1;

Bytes encode(const Packet &packet)
{
    Bytes bytes(PACKET_MAX_SIZE);
    bytes.resize(packet_encode(&packet, bytes.data(), bytes.size()));
    return bytes;
}

Bytes encode_reading(const Reading &reading)
{
    Packet packet = {};
    reading_to_packet(&reading, &packet);
    return encode(packet);
}

const Bytes GOOD_PACKET = encode_reading({1, 300, 1000, 0});

tcp::socket connect_to(Server &server, boost::asio::io_context &io_context)
{
    tcp::socket socket(io_context);
    socket.connect({boost::asio::ip::make_address("127.0.0.1"), server.port()});
    socket.set_option(tcp::no_delay(true)); // send every piece straight away
    return socket;
}

// Reads until the server closes the connection. Returns the reply code.
int read_reply(tcp::socket &socket)
{
    Bytes bytes;
    boost::system::error_code error;
    boost::asio::read(socket, boost::asio::dynamic_buffer(bytes), error);

    PacketParser parser;
    parser_init(&parser);
    for (uint8_t byte : bytes)
    {
        uint8_t code = 0;
        if (parser_feed(&parser, byte) == PARSE_PACKET_READY &&
            reply_from_packet(&parser.packet, &code))
        {
            return code;
        }
    }
    return NO_REPLY;
}

// Sends the pieces with a pause after each one, then returns the reply code.
int send_pieces(Server &server, const std::vector<Bytes> &pieces, milliseconds pause)
{
    std::thread server_thread([&] { server.serve_one(); });
    boost::asio::io_context io_context;
    tcp::socket socket = connect_to(server, io_context);

    for (const Bytes &piece : pieces)
    {
        boost::system::error_code ignored; // the server may have hung up
        boost::asio::write(socket, boost::asio::buffer(piece), ignored);
        std::this_thread::sleep_for(pause);
    }

    int reply = read_reply(socket);
    server_thread.join();
    return reply;
}

int send_bytes(Server &server, const Bytes &bytes)
{
    return send_pieces(server, {bytes}, milliseconds(0));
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
    options.read_timeout = milliseconds(1000);
    options.log_path = (folder / "device.log").string();
    Server server(options);

    CHECK(send_bytes(server, GOOD_PACKET) == REPLY_OK);
    CHECK(send_bytes(server, encode_reading({2, 400, 1000, 0})) == REPLY_ALERT);

    // Split by TCP into two pieces.
    Bytes first(GOOD_PACKET.begin(), GOOD_PACKET.begin() + 5);
    Bytes second(GOOD_PACKET.begin() + 5, GOOD_PACKET.end());
    CHECK(send_pieces(server, {first, second}, milliseconds(100)) == REPLY_OK);

    // Damaged on the way.
    Bytes damaged = GOOD_PACKET;
    damaged[5] ^= 0x01;
    CHECK(send_bytes(server, damaged) == REPLY_ERROR);

    // A good packet of the wrong type.
    Packet wrong_type = {};
    reply_to_packet(REPLY_OK, &wrong_type);
    CHECK(send_bytes(server, encode(wrong_type)) == REPLY_ERROR);

    // Not a packet at all, such as the old text format.
    CHECK(send_bytes(server, Bytes(100, 'A')) == REPLY_ERROR);

    // Half a packet, then silence.
    CHECK(send_bytes(server, first) == NO_REPLY);
    CHECK(send_bytes(server, GOOD_PACKET) == REPLY_OK);

    // One byte now and then must not keep the server busy past the deadline.
    // Sending all of them takes 4 seconds.
    {
        boost::asio::io_context io_context;
        tcp::socket socket = connect_to(server, io_context);
        std::thread sender([&] {
            for (int i = 0; i < 10; i++)
            {
                Bytes one_byte = {0x00};
                boost::system::error_code ignored;
                boost::asio::write(socket, boost::asio::buffer(one_byte), ignored);
                std::this_thread::sleep_for(milliseconds(400));
            }
        });
        auto start = std::chrono::steady_clock::now();
        server.serve_one();
        auto waited = std::chrono::steady_clock::now() - start;
        sender.join();
        CHECK(waited >= milliseconds(900));
        CHECK(waited < milliseconds(3000));
    }
    CHECK(send_bytes(server, GOOD_PACKET) == REPLY_OK);

    // Client connects and closes without sending anything.
    {
        boost::asio::io_context io_context;
        connect_to(server, io_context).close();
        server.serve_one();
    }
    CHECK(send_bytes(server, GOOD_PACKET) == REPLY_OK);

    // Client drops the connection abruptly (TCP reset).
    {
        boost::asio::io_context io_context;
        tcp::socket socket = connect_to(server, io_context);
        socket.set_option(boost::asio::socket_base::linger(true, 0));
        socket.close();
        server.serve_one();
    }
    CHECK(send_bytes(server, GOOD_PACKET) == REPLY_OK);

    // Client connects and stays silent: the server gives up on it.
    {
        boost::asio::io_context io_context;
        tcp::socket socket = connect_to(server, io_context);
        auto start = std::chrono::steady_clock::now();
        server.serve_one();
        auto waited = std::chrono::steady_clock::now() - start;
        CHECK(waited >= milliseconds(900));
        CHECK(waited < milliseconds(5000));
    }
    CHECK(send_bytes(server, GOOD_PACKET) == REPLY_OK);

    std::string log = read_file(folder / "device.log");
    CHECK(log.find("RAW: " + to_hex(GOOD_PACKET) + "\n") != std::string::npos);
    CHECK(log.find("Reading -> DEVICE: 1, TEMP: 30.0 C, PRESSURE: 100.0 kPa, STATUS: 0") !=
          std::string::npos);
    CHECK(log.find("ALERT -> High temperature detected") != std::string::npos);
    CHECK(log.find("REJECTED -> damaged packet") != std::string::npos);
    CHECK(log.find("REJECTED -> not a sensor reading") != std::string::npos);
    CHECK(log.find("REJECTED -> no packet found") != std::string::npos);
    CHECK(log.find("REJECTED -> incomplete packet") != std::string::npos);

    std::filesystem::remove_all(folder);
    return finish_tests("server");
}
