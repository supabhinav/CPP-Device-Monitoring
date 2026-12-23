# C++ Device Monitor

A TCP device monitoring server and client in C++17 with Boost.Asio. The client simulates sensors sending telemetry. The server validates each message, raises alerts when readings are too high, and logs the result.

```text
Device client --TCP--> Server --> Parser --> Validation and alerts --> Log file
```

## Example

The client sends:

```text
DEVICE:sensor1;TEMP:40;PRESSURE:113;STATUS:OK
```

The server prints:

```text
Parsed Data:
  DEVICE   = sensor1
  TEMP     = 40
  PRESSURE = 113
  STATUS   = OK
WARNING: High temperature detected!
WARNING: High pressure detected!
```

and replies `ACK: data received with alerts`. Messages with missing fields or invalid numbers get an error reply instead.

| Reading | Alert when |
|---|---|
| Temperature | above 35 |
| Pressure | above 110 |

## Build

You need a C++17 compiler and Boost.Asio.

```bash
mkdir -p build logs
clang++ -std=c++17 src/server.cpp src/parser.cpp src/logger.cpp -o build/server
clang++ -std=c++17 src/client.cpp -o build/client
clang++ -std=c++17 tests/test_parser.cpp src/parser.cpp -o build/test_parser
```

The server writes to `logs/device.log` and skips logging if the `logs` folder doesn't exist.

## Run

```bash
./build/server         # listens on port 8081
./build/client         # in a second terminal: sends six messages from three sensors
```

## Test

```bash
./build/test_parser
```

This checks parsing, required fields and number conversion for a valid message. [TEST_PROCEDURE.md](TEST_PROCEDURE.md) covers the manual checks, and [SPEC.md](SPEC.md) describes the message format and behaviour.

To watch the traffic in Wireshark, capture on the loopback interface with this display filter:

```text
tcp.port == 8081
```

## Project structure

```text
include/     parser and logger headers
src/         server, client, parser, logger
tests/       parser test
```

## Limitations

- The server handles one client at a time and reads one message per connection.
- Alert thresholds are fixed in the code.
- Traffic is not encrypted.

## Author

Abhinav Jha, M.Tech CSE, NIT Silchar · [GitHub](https://github.com/supabhinav)
