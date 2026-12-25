#include "../include/parser.h"
#include "check.h"

int main()
{
    auto data = parse_message("DEVICE:sensor1;TEMP:40;PRESSURE:113;STATUS:OK");
    CHECK(data["DEVICE"] == "sensor1");
    CHECK(data["TEMP"] == "40");
    CHECK(data["PRESSURE"] == "113");
    CHECK(data["STATUS"] == "OK");
    CHECK(has_required_fields(data));

    // Spaces and line endings around a value are removed.
    CHECK(parse_message(" TEMP : 40 \r\n")["TEMP"] == "40");

    // Missing or empty fields.
    CHECK(!has_required_fields(parse_message("")));
    CHECK(!has_required_fields(parse_message("DEVICE:sensor1;TEMP:40;STATUS:OK")));
    CHECK(!has_required_fields(parse_message("DEVICE:sensor1;TEMP:;PRESSURE:1;STATUS:OK")));

    int number = 0;
    CHECK(safe_to_int("40", number) && number == 40);
    CHECK(safe_to_int("-5", number) && number == -5);
    CHECK(!safe_to_int("", number));
    CHECK(!safe_to_int("abc", number));
    CHECK(!safe_to_int("40abc", number));
    CHECK(!safe_to_int("4.5", number));
    CHECK(!safe_to_int("99999999999", number));

    return finish_tests("parser");
}
