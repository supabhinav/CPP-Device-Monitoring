#include "../include/message_handler.h"
#include "check.h"

int main()
{
    // Exactly on both limits: no alert.
    auto result = handle_message("DEVICE:s1;TEMP:35;PRESSURE:110;STATUS:OK");
    CHECK(result.valid);
    CHECK(result.alerts.empty());
    CHECK(result.response == "ACK: data received\n");

    result = handle_message("DEVICE:s1;TEMP:36;PRESSURE:110;STATUS:OK");
    CHECK(result.alerts.size() == 1);
    CHECK(!result.alerts.empty() && result.alerts[0] == "High temperature detected");
    CHECK(result.response == "ACK: data received with alerts\n");

    result = handle_message("DEVICE:s1;TEMP:35;PRESSURE:111;STATUS:OK");
    CHECK(result.alerts.size() == 1);
    CHECK(!result.alerts.empty() && result.alerts[0] == "High pressure detected");

    result = handle_message("DEVICE:s1;TEMP:40;PRESSURE:115;STATUS:OK");
    CHECK(result.alerts.size() == 2);

    result = handle_message("DEVICE:s1;TEMP:40;STATUS:OK");
    CHECK(!result.valid);
    CHECK(result.response == "ERROR: malformed device message\n");

    result = handle_message("DEVICE:s1;TEMP:abc;PRESSURE:113;STATUS:OK");
    CHECK(!result.valid);
    CHECK(result.response == "ERROR: invalid numeric field\n");

    return finish_tests("message handler");
}
