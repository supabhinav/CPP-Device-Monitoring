#include "../protocol/packet.h"
#include "check.h"
#include <vector>

using Bytes = std::vector<uint8_t>;

// Device 1, -5.5 C, 101.3 kPa, status OK.
// The CRC (E3 2C) was calculated separately with Python's binascii.crc_hqx.
const Bytes GOOD_PACKET = {0xAA, 0x06, 0x01, 0x01, 0xFF, 0xC9,
                           0x03, 0xF5, 0x00, 0xE3, 0x2C};

struct Counts
{
    int ready = 0;
    int errors = 0;
};

Counts feed(PacketParser &parser, const Bytes &bytes)
{
    Counts counts;
    for (uint8_t byte : bytes)
    {
        ParseResult result = parser_feed(&parser, byte);
        counts.ready += (result == PARSE_PACKET_READY);
        counts.errors += (result == PARSE_ERROR);
    }
    return counts;
}

Bytes encode(const Packet &packet)
{
    Bytes bytes(PACKET_MAX_SIZE);
    bytes.resize(packet_encode(&packet, bytes.data(), bytes.size()));
    return bytes;
}

void test_crc()
{
    // The standard check value for CRC-16/CCITT-FALSE.
    const Bytes digits = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    CHECK(crc16(digits.data(), digits.size()) == 0x29B1);
    CHECK(crc16(nullptr, 0) == 0xFFFF);
}

void test_encode()
{
    Reading reading = {1, -55, 1013, 0};
    Packet packet = {};
    reading_to_packet(&reading, &packet);
    CHECK(encode(packet) == GOOD_PACKET);

    uint8_t buffer[PACKET_MAX_SIZE];
    CHECK(packet_encode(&packet, buffer, GOOD_PACKET.size()) == GOOD_PACKET.size());
    CHECK(packet_encode(&packet, buffer, GOOD_PACKET.size() - 1) == 0);

    packet.length = PACKET_MAX_DATA + 1;
    CHECK(packet_encode(&packet, buffer, sizeof(buffer)) == 0);
}

void test_decode()
{
    PacketParser parser;
    parser_init(&parser);

    // Fed one byte at a time: only the last byte completes the packet.
    Counts counts = feed(parser, Bytes(GOOD_PACKET.begin(), GOOD_PACKET.end() - 1));
    CHECK(counts.ready == 0 && counts.errors == 0);
    CHECK(parser_feed(&parser, GOOD_PACKET.back()) == PARSE_PACKET_READY);

    Reading reading = {};
    CHECK(reading_from_packet(&parser.packet, &reading));
    CHECK(reading.device_id == 1);
    CHECK(reading.temperature == -55);
    CHECK(reading.pressure == 1013);
    CHECK(reading.status == 0);

    Packet other = parser.packet;
    other.type = 99;
    CHECK(!reading_from_packet(&other, &reading));
    other = parser.packet;
    other.length = 5;
    CHECK(!reading_from_packet(&other, &reading));
}

void test_reply()
{
    Packet packet = {};
    reply_to_packet(REPLY_ALERT, &packet);

    PacketParser parser;
    parser_init(&parser);
    CHECK(feed(parser, encode(packet)).ready == 1);

    uint8_t code = 0;
    CHECK(reply_from_packet(&parser.packet, &code));
    CHECK(code == REPLY_ALERT);

    // Replies and readings must not be mixed up.
    Reading reading = {};
    CHECK(!reading_from_packet(&packet, &reading));
    reading_to_packet(&reading, &packet);
    CHECK(!reply_from_packet(&packet, &code));
}

void test_packet_sizes()
{
    // Every allowed size, filled with start bytes to try to confuse the parser.
    PacketParser parser;
    parser_init(&parser);

    for (int length = 0; length <= PACKET_MAX_DATA; length++)
    {
        Packet packet = {};
        packet.type = 7;
        packet.length = static_cast<uint8_t>(length);
        for (uint8_t &byte : packet.data)
        {
            byte = PACKET_START;
        }

        Counts counts = feed(parser, encode(packet));
        CHECK(counts.ready == 1 && counts.errors == 0);
        CHECK(parser.packet.length == length);
    }
}

void test_damaged_packets()
{
    // Flip each bit in turn. No damaged packet may be accepted.
    for (size_t bit = 0; bit < GOOD_PACKET.size() * 8; bit++)
    {
        Bytes damaged = GOOD_PACKET;
        damaged[bit / 8] ^= static_cast<uint8_t>(1 << (bit % 8));

        PacketParser parser;
        parser_init(&parser);
        CHECK(feed(parser, damaged).ready == 0);
    }
}

void test_recovery()
{
    PacketParser parser;
    parser_init(&parser);

    // Noise before a packet is skipped.
    feed(parser, {0x00, 0x12, 0xFF});
    CHECK(feed(parser, GOOD_PACKET).ready == 1);

    // Damaged data: that packet is lost, the next one is fine.
    Bytes damaged = GOOD_PACKET;
    damaged[5] ^= 0x01;
    Counts counts = feed(parser, damaged);
    CHECK(counts.ready == 0 && counts.errors == 1);
    CHECK(feed(parser, GOOD_PACKET).ready == 1);

    // Length too large.
    CHECK(feed(parser, {PACKET_START, PACKET_MAX_DATA + 1}).errors == 1);
    CHECK(feed(parser, GOOD_PACKET).ready == 1);

    // A stray start byte directly before a packet.
    CHECK(feed(parser, {PACKET_START}).ready == 0);
    CHECK(feed(parser, GOOD_PACKET).ready == 1);

    // A packet cut off halfway may take the next packets with it,
    // but the parser must find its way back.
    feed(parser, Bytes(GOOD_PACKET.begin(), GOOD_PACKET.begin() + 5));
    int ready = 0;
    for (int i = 0; i < 5; i++)
    {
        ready += feed(parser, GOOD_PACKET).ready;
    }
    CHECK(ready >= 3);
}

int main()
{
    test_crc();
    test_encode();
    test_decode();
    test_reply();
    test_packet_sizes();
    test_damaged_packets();
    test_recovery();
    return finish_tests("packet");
}
