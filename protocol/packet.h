/*
 * Packet format shared by the device firmware and the PC server.
 * Plain C99, no memory allocation, no operating system calls.
 *
 *   start (0xAA) | length | type | data (length bytes) | CRC16 (2 bytes)
 *
 * Numbers larger than one byte are sent high byte first (big-endian).
 * The CRC covers length, type and data.
 */
#ifndef PACKET_H
#define PACKET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PACKET_START 0xAA
#define PACKET_MAX_DATA 32
#define PACKET_OVERHEAD 5 /* start, length, type and two CRC bytes */
#define PACKET_MAX_SIZE (PACKET_MAX_DATA + PACKET_OVERHEAD)

#define PACKET_TYPE_READING 1
#define READING_DATA_SIZE 6

/* The server's answer. Its data is one of the REPLY_ codes. */
#define PACKET_TYPE_REPLY 2
#define REPLY_DATA_SIZE 1
#define REPLY_OK 0
#define REPLY_ALERT 1 /* reading accepted, but it raised an alert */
#define REPLY_ERROR 2 /* packet not accepted */

typedef struct
{
    uint8_t type;
    uint8_t length; /* number of bytes used in data */
    uint8_t data[PACKET_MAX_DATA];
} Packet;

typedef struct
{
    uint8_t device_id;
    int16_t temperature; /* tenths of a degree C: 253 means 25.3 */
    uint16_t pressure;   /* tenths of a kPa: 1013 means 101.3 */
    uint8_t status;      /* 0 means OK */
} Reading;

/* CRC-16/CCITT-FALSE: polynomial 0x1021, starting value 0xFFFF. */
uint16_t crc16(const uint8_t *bytes, size_t length);

/* Writes the packet as bytes, ready to send. Returns the number of bytes
 * written, or 0 if the data is too long or the buffer is too small. */
size_t packet_encode(const Packet *packet, uint8_t *buffer, size_t buffer_size);

/* Convert between a sensor reading and a packet.
 * reading_from_packet returns false if the packet is not a reading. */
void reading_to_packet(const Reading *reading, Packet *packet);
bool reading_from_packet(const Packet *packet, Reading *reading);

/* The same for a reply code. */
void reply_to_packet(uint8_t code, Packet *packet);
bool reply_from_packet(const Packet *packet, uint8_t *code);

typedef enum
{
    PARSER_WAIT_START,
    PARSER_LENGTH,
    PARSER_TYPE,
    PARSER_DATA,
    PARSER_CRC_HIGH,
    PARSER_CRC_LOW
} ParserState;

typedef enum
{
    PARSE_IN_PROGRESS, /* keep feeding bytes */
    PARSE_PACKET_READY,
    PARSE_ERROR /* bad length or CRC, packet dropped */
} ParseResult;

typedef struct
{
    ParserState state;
    uint8_t received; /* data bytes received so far */
    uint16_t crc;     /* CRC received from the sender */
    Packet packet;
} PacketParser;

void parser_init(PacketParser *parser);

/* Feed one received byte. On PARSE_PACKET_READY, read parser->packet before
 * feeding the next byte. After an error, just keep feeding bytes: the parser
 * looks for the next start byte by itself. */
ParseResult parser_feed(PacketParser *parser, uint8_t byte);

#ifdef __cplusplus
}
#endif

#endif
