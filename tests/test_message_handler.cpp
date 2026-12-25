#include "../include/message_handler.h"
#include "check.h"

MessageResult handle(const Reading &reading)
{
    Packet packet = {};
    reading_to_packet(&reading, &packet);
    return handle_packet(packet);
}

int main()
{
    // Exactly on both limits: no alert.
    MessageResult result = handle({1, 350, 1100, 0});
    CHECK(result.valid);
    CHECK(result.alerts.empty());
    CHECK(result.reply == REPLY_OK);

    result = handle({1, 351, 1100, 0});
    CHECK(result.valid);
    CHECK(result.alerts.size() == 1);
    CHECK(!result.alerts.empty() && result.alerts[0] == "High temperature detected");
    CHECK(result.reply == REPLY_ALERT);

    result = handle({1, 350, 1101, 0});
    CHECK(result.alerts.size() == 1);
    CHECK(!result.alerts.empty() && result.alerts[0] == "High pressure detected");

    result = handle({1, 400, 1150, 0});
    CHECK(result.alerts.size() == 2);

    // Below zero is not a high temperature.
    result = handle({1, -55, 1013, 0});
    CHECK(result.valid && result.alerts.empty());

    // A valid packet that is not a reading.
    Packet packet = {};
    reply_to_packet(REPLY_OK, &packet);
    result = handle_packet(packet);
    CHECK(!result.valid);
    CHECK(result.error == "not a sensor reading");
    CHECK(result.reply == REPLY_ERROR);

    Reading reading = {1, -55, 1013, 0};
    CHECK(describe_reading(reading) ==
          "DEVICE: 1, TEMP: -5.5 C, PRESSURE: 101.3 kPa, STATUS: 0");
    reading = {255, -5, 0, 2};
    CHECK(describe_reading(reading) ==
          "DEVICE: 255, TEMP: -0.5 C, PRESSURE: 0.0 kPa, STATUS: 2");

    return finish_tests("message handler");
}
