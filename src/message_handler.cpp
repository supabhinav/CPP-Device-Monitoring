#include "../include/message_handler.h"
#include <cstdlib>

namespace
{
    // 253 becomes "25.3" and -5 becomes "-0.5".
    std::string tenths_to_text(int value)
    {
        int size = std::abs(value);
        return (value < 0 ? "-" : "") +
               std::to_string(size / 10) + "." + std::to_string(size % 10);
    }
}

MessageResult reject(const std::string &error)
{
    MessageResult result;
    result.error = error;
    return result;
}

MessageResult handle_packet(const Packet &packet)
{
    MessageResult result;

    if (!reading_from_packet(&packet, &result.reading))
    {
        return reject("not a sensor reading");
    }

    if (result.reading.temperature > MAX_TEMPERATURE)
    {
        result.alerts.push_back("High temperature detected");
    }

    if (result.reading.pressure > MAX_PRESSURE)
    {
        result.alerts.push_back("High pressure detected");
    }

    result.valid = true;
    result.reply = result.alerts.empty() ? REPLY_OK : REPLY_ALERT;
    return result;
}

std::string describe_reading(const Reading &reading)
{
    return "DEVICE: " + std::to_string(reading.device_id) +
           ", TEMP: " + tenths_to_text(reading.temperature) + " C" +
           ", PRESSURE: " + tenths_to_text(reading.pressure) + " kPa" +
           ", STATUS: " + std::to_string(reading.status);
}
