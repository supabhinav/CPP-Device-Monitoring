
# TEST PROCEDURE - C++ Device Monitor

## 1. Objective

The objective of this test procedure is to verify that the C++ Device Monitor:

- Accepts TCP connections
- Processes valid readings
- Rejects damaged or incomplete packets
- Detects threshold violations
- Logs system activity correctly
- Returns appropriate responses to the client

---

## 2. Test Environment

- Operating System: Linux, macOS or Windows
- Language: C++
- Library: Boost.Asio
- Communication Protocol: TCP
- Port: 8081

---

## 3. Build Instructions

```bash
cmake -S . -B build
cmake --build build
```

## 4. Execution Steps

Step 1: Start Server
./build/server
Expected output:
Server is listening on 127.0.0.1 port 8081...

Step 2: Run Client
Open a new terminal:
./build/client

Step 3: Run Automated Tests
ctest --test-dir build --output-on-failure
Expected output:
100% tests passed

## 5. Test Cases

The bundled client covers cases 1 to 3. The automated tests cover all of cases 1 to 7.

| # | Case | Input | Expected reply |
|---|---|---|---|
| 1 | Normal reading | 30.0 C, 100.0 kPa | OK |
| 2 | High temperature | 36.0 C, 109.0 kPa | OK, with alerts |
| 3 | Both alerts | 40.0 C, 115.0 kPa | OK, with alerts |
| 4 | High pressure only | 35.0 C, 110.1 kPa | OK, with alerts |
| 5 | Damaged packet | One bit changed | Packet not accepted |
| 6 | Packet split in two | Short pause in the middle | OK |
| 7 | Half a packet, then silence | First 5 bytes only | None, disconnected after the time limit |

Test Case 8: Log Verification

Action
cat logs/device.log
Expected Result
Log file contains:
Timestamp
Raw bytes
The reading, or the rejection reason
Alerts (if any)

Test Case 9: Network Verification (tcpdump)

Command (use lo instead of lo0 on Linux)
sudo tcpdump -i lo0 port 8081 -X
Expected Result
Last packet sent by the client:
AA 06 01 03 01 90 04 7E 00 5C 2C
Reply from the server:
AA 01 02 01 8D EF

## 6. Pass Criteria

The system passes all tests if:

All valid inputs are processed correctly

Invalid inputs are rejected

Alerts are triggered based on thresholds

Logs are written correctly

Network communication is verified

Automated tests pass successfully

## 7. Conclusion

This test procedure validates the correctness, reliability, and robustness of the C++ Device Monitor system across normal and edge-case scenarios.
