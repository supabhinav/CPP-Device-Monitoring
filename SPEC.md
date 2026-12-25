# SPECIFICATION - C++ Device Monitor

## 1. Purpose

The C++ Device Monitor is a lightweight industrial-style telemetry monitoring system built using a TCP client-server architecture.

The system simulates real-world device communication by receiving binary packets, checking and parsing telemetry data, detecting abnormal conditions, and logging system activity.

---

## 2. System Overview

The system consists of:

- **Client**: Sends device telemetry data over TCP
- **Server**: Receives, validates, parses, analyzes, and logs the data
- **Packet Module**: Builds packets and extracts them from received bytes, in plain C
- **Logger Module**: Writes processed data and alerts to a log file

---

## 3. Packet Format

Both directions use the same binary packet, implemented in `protocol/`:

| Field | Size | Meaning |
|---|---|---|
| Start | 1 byte | Always 0xAA |
| Length | 1 byte | Number of data bytes, 0 to 32 |
| Type | 1 byte | 1 = sensor reading, 2 = reply |
| Data | Length bytes | Depends on the type |
| CRC | 2 bytes | CRC-16/CCITT-FALSE of length, type and data |

Numbers larger than one byte are sent high byte first.

Data of a sensor reading (6 bytes):

| Field | Size | Meaning |
|---|---|---|
| Device ID | 1 byte | 0 to 255 |
| Temperature | 2 bytes, signed | Tenths of a degree C |
| Pressure | 2 bytes, unsigned | Tenths of a kPa |
| Status | 1 byte | 0 = OK, other values not defined yet |

Example: device 1, -5.5 C, 101.3 kPa, status OK:

```text
AA 06 01 01 FF C9 03 F5 00 E3 2C
```

---

## 4. Receiving

TCP may deliver a packet in several pieces, so the server feeds bytes to the parser one at a time until the packet is complete.

A client has 5 seconds to send a whole packet.

## 5. Rejected Packets

| Reason in the log | Cause |
|---|---|
| damaged packet | Wrong CRC, or length above 32 |
| incomplete packet | The client stopped or disconnected partway |
| no packet found | 37 bytes received without a complete packet |
| not a sensor reading | Valid packet of another type or size |

## 6. Alert Conditions

The server evaluates incoming data against predefined thresholds:

Parameter Condition Alert
TEMP > 35.0 C High temperature detected
PRESSURE > 110.0 kPa High pressure detected

Multiple alerts may be triggered simultaneously.

## 7. Server Replies

The server answers with a packet of type 2 holding one byte:

| Code | Meaning |
|---|---|
| 0 | Reading accepted |
| 1 | Reading accepted, with alerts |
| 2 | Packet not accepted |

Example, accepted with alerts:

```text
AA 01 02 01 8D EF
```

A client that runs out of time is disconnected without a reply.

## 8. Logging

All received packets, including rejected ones, are recorded in:

logs/device.log

Each log entry includes:

Timestamp

Raw bytes in hexadecimal

The reading, or the reason the packet was rejected

Alert messages (if any)

## 9. Network Configuration

Protocol: TCP

Port: 8081 by default

Interface: localhost (127.0.0.1) by default

Both can be changed with command line arguments: server [address] [port]

## 10. System Limitations

Uses synchronous socket processing

Handles one client request per connection

Threshold values are hardcoded

No authentication or encryption

## 11. Future Improvements

Asynchronous communication using Boost.Asio

Configurable thresholds via external config file

Multi-client concurrent handling

Secure communication (TLS)

Integration with industrial protocols (Modbus/OPC)

Advanced monitoring dashboard
