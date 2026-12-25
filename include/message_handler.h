#ifndef MESSAGE_HANDLER_H
#define MESSAGE_HANDLER_H

#include <map>
#include <string>
#include <vector>

const int MAX_TEMP = 35;
const int MAX_PRESSURE = 110;

struct MessageResult
{
    bool valid = false;
    std::string error;                       // set when valid is false
    std::map<std::string, std::string> data; // the parsed fields
    std::vector<std::string> alerts;
    std::string response;                    // the reply for the client
};

// Parses and checks one message. Does no networking, so it is easy to test.
MessageResult handle_message(const std::string &message);

#endif
