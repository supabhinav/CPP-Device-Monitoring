# SPECIFICATION - C++ Device Monitor

## 1. Purpose

The C++ Device Monitor is a lightweight industrial-style telemetry monitoring system built using a TCP client-server architecture.

The system simulates real-world device communication by receiving structured messages, validating and parsing telemetry data, detecting abnormal conditions, and logging system activity.

---

## 2. System Overview

The system consists of:

- **Client**: Sends device telemetry data over TCP
- **Server**: Receives, validates, parses, analyzes, and logs the data
- **Parser Module**: Extracts structured data from raw messages
- **Logger Module**: Writes processed data and alerts to a log file

---

## 3. Message Format

The client sends messages in the following format:

```text
DEVICE:sensor1;TEMP:40;PRESSURE:113;STATUS:OK
```

---

## 4. Required Fields

Each message must include the following fields:

DEVICE

TEMP

PRESSURE

STATUS

If any field is missing, the message is considered invalid.

## 5. Input Validation Rules

5.1 Field Validation

All required fields must be present

Fields must follow KEY:VALUE format

5.2 Numeric Validation

TEMP must be a valid integer

PRESSURE must be a valid integer

If validation fails, the server returns:

ERROR: malformed device message

or

ERROR: invalid numeric field

5.3 Message Size

Messages longer than 1024 bytes are rejected with:

ERROR: message too long

## 6. Alert Conditions

The server evaluates incoming data against predefined thresholds:

Parameter Condition Alert
TEMP > 35 High temperature detected
PRESSURE > 110 High pressure detected

Multiple alerts may be triggered simultaneously.

## 7. Server Responses

The server responds with one of the following:

ACK: data received

ACK: data received with alerts

ERROR: malformed device message

ERROR: invalid numeric field

ERROR: message too long

A client that sends nothing for 5 seconds is disconnected without a reply.

## 8. Logging

All received messages, including rejected ones, are recorded in:

logs/device.log

Each log entry includes:

Timestamp

Raw message

Parsed values, or the reason the message was rejected

Alert messages (if any)

Line breaks and other unprintable characters are written as codes such as \x0A.

## 9. Network Configuration

Protocol: TCP

Port: 8081 by default

Interface: localhost (127.0.0.1) by default

Both can be changed with command line arguments: server [address] [port]

## 10. System Limitations

Uses synchronous socket processing

Handles one client request per connection

Messages have no end marker, so a message split by TCP may be misread

Threshold values are hardcoded

No authentication or encryption

## 11. Future Improvements

Asynchronous communication using Boost.Asio

Configurable thresholds via external config file

Multi-client concurrent handling

Secure communication (TLS)

Integration with industrial protocols (Modbus/OPC)

Advanced monitoring dashboard

## 12. Binary Packet Format

Implemented and tested in `protocol/`. The server and client still use the text format from section 3.

| Field | Size | Meaning |
|---|---|---|
| Start | 1 byte | Always 0xAA |
| Length | 1 byte | Number of data bytes, 0 to 32 |
| Type | 1 byte | 1 = sensor reading |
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
