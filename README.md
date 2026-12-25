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

You need a C++17 compiler, CMake 3.16 or newer, and Boost.

```bash
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/server         # listens on 127.0.0.1 port 8081
./build/client         # in a second terminal: sends six messages from three sensors
```

Both accept an optional address and port, for example `./build/server 127.0.0.1 9000`.

By default only programs on the same computer can connect. `./build/server 0.0.0.0` accepts devices from the network. There is no authentication, so only do this on a network you trust.

Every message, including rejected ones, is written to `logs/device.log`. The folder is created if needed.

## Test

```bash
ctest --test-dir build --output-on-failure
```

The tests cover parsing, alert limits, binary packets, and a real server on a free port with silent, disconnecting and oversized clients. [TEST_PROCEDURE.md](TEST_PROCEDURE.md) covers the manual checks, and [SPEC.md](SPEC.md) describes the message format and behaviour.

To watch the traffic in Wireshark, capture on the loopback interface with this display filter:

```text
tcp.port == 8081
```

## Project structure

```text
include/     headers
protocol/    binary packet format in C, for the server and future device firmware
src/         server, client, message handler, parser, logger
tests/       parser, message handler, server and packet tests
```

## Limitations

- The server handles one client at a time and reads one message per connection.
- A client that sends nothing is disconnected after 5 seconds, and others wait during that time.
- Messages have no end marker, so one that TCP splits into pieces may be misread. The packet format in `protocol/` solves this, but the server and client do not use it yet.
- Alert thresholds are fixed in the code.
- Traffic is not encrypted.

## Author

Abhinav Jha, M.Tech CSE, NIT Silchar · [GitHub](https://github.com/supabhinav)
