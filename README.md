# C++ Device Monitor

A TCP device monitoring server and client in C++17 with Boost.Asio. The client simulates sensors sending readings as small binary packets. The server checks each packet, raises alerts when readings are too high, and logs the result.

```text
Device client --TCP--> Server --> Packet parser --> CRC check and alerts --> Log file
```

## Example

The client sends this packet for device 3, 40.0 C and 115.0 kPa:

```text
AA 06 01 03 01 90 04 7E 00 5C 2C
```

The server prints:

```text
Received: AA 06 01 03 01 90 04 7E 00 5C 2C
Reading: DEVICE: 3, TEMP: 40.0 C, PRESSURE: 115.0 kPa, STATUS: 0
WARNING: High temperature detected!
WARNING: High pressure detected!
```

and sends back a reply packet that means "OK, with alerts". Damaged or incomplete packets are rejected and logged. [SPEC.md](SPEC.md) explains every byte.

| Reading | Alert when |
|---|---|
| Temperature | above 35.0 C |
| Pressure | above 110.0 kPa |

## Build

You need a C and C++17 compiler, CMake 3.16 or newer, and Boost.

```bash
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/server         # listens on 127.0.0.1 port 8081
./build/client         # in a second terminal: sends six readings from three sensors
```

Both accept an optional address and port, for example `./build/server 127.0.0.1 9000`.

By default only programs on the same computer can connect. `./build/server 0.0.0.0` accepts devices from the network. There is no authentication, so only do this on a network you trust.

Every packet, including rejected ones, is written to `logs/device.log`. The folder is created if needed.

## Test

```bash
ctest --test-dir build --output-on-failure
```

The tests cover the packet format, alert limits, and a real server on a free port with split and damaged packets and silent, slow and disconnecting clients. GitHub Actions runs them on Linux and Windows, and also runs the real server and client together. [TEST_PROCEDURE.md](TEST_PROCEDURE.md) covers the manual checks, and [SPEC.md](SPEC.md) describes the message format and behaviour.

To watch the traffic in Wireshark, capture on the loopback interface with this display filter:

```text
tcp.port == 8081
```

## Project structure

```text
include/     headers
protocol/    binary packet format in C, shared with future device firmware
src/         server, client, message handler, logger
tests/       packet, message handler, server and argument tests
```

## Limitations

- The server handles one client at a time and reads one packet per connection.
- A client has 5 seconds to send a whole packet, and others wait during that time.
- The status byte is logged but does not raise an alert.
- Alert thresholds are fixed in the code.
- Traffic is not encrypted. The CRC detects accidental damage, not tampering.

## Author

Abhinav Jha, M.Tech CSE, NIT Silchar · [GitHub](https://github.com/supabhinav)
