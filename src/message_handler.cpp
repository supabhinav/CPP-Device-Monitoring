#include "../include/message_handler.h"
#include "../include/parser.h"

namespace
{
    MessageResult reject(MessageResult result, const std::string &error)
    {
        result.error = error;
        result.response = "ERROR: " + error + "\n";
        return result;
    }
}

MessageResult handle_message(const std::string &message)
{
    MessageResult result;
    result.data = parse_message(message);

    if (!has_required_fields(result.data))
    {
        return reject(result, "malformed device message");
    }

    int temp = 0;
    int pressure = 0;

    if (!safe_to_int(result.data["TEMP"], temp) ||
        !safe_to_int(result.data["PRESSURE"], pressure))
    {
        return reject(result, "invalid numeric field");
    }

    if (temp > MAX_TEMP)
    {
        result.alerts.push_back("High temperature detected");
    }

    if (pressure > MAX_PRESSURE)
    {
        result.alerts.push_back("High pressure detected");
    }

    result.valid = true;
    result.response = result.alerts.empty()
                          ? "ACK: data received\n"
                          : "ACK: data received with alerts\n";
    return result;
}
