#ifndef MESSAGE_HANDLER_H
#define MESSAGE_HANDLER_H

#include <cstdint>
#include <string>
#include <vector>
#include "../protocol/packet.h"

// In tenths, like the values in a Reading.
const int MAX_TEMPERATURE = 350; // 35.0 C
const int MAX_PRESSURE = 1100;   // 110.0 kPa

struct MessageResult
{
    bool valid = false;
    std::string error;    // set when valid is false
    Reading reading = {}; // set when valid is true
    std::vector<std::string> alerts;
    uint8_t reply = REPLY_ERROR; // the code to send back
};

// Checks one packet. Does no networking, so it is easy to test.
MessageResult handle_packet(const Packet &packet);

// The result for something that cannot be accepted.
MessageResult reject(const std::string &error);

// For example "DEVICE: 1, TEMP: -5.5 C, PRESSURE: 101.3 kPa, STATUS: 0".
std::string describe_reading(const Reading &reading);

#endif
