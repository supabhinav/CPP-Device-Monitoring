#include "packet.h"

#include <string.h>

/* Adds one byte to a CRC, one bit at a time. */
static uint16_t crc16_add(uint16_t crc, uint8_t byte)
{
    crc = (uint16_t)(crc ^ (byte << 8));

    for (int bit = 0; bit < 8; bit++)
    {
        if (crc & 0x8000)
        {
            crc = (uint16_t)((crc << 1) ^ 0x1021);
        }
        else
        {
            crc = (uint16_t)(crc << 1);
        }
    }

    return crc;
}

uint16_t crc16(const uint8_t *bytes, size_t length)
{
    uint16_t crc = 0xFFFF;

    for (size_t i = 0; i < length; i++)
    {
        crc = crc16_add(crc, bytes[i]);
    }

    return crc;
}

/* The CRC that this packet should have. */
static uint16_t packet_crc(const Packet *packet)
{
    uint16_t crc = 0xFFFF;
    crc = crc16_add(crc, packet->length);
    crc = crc16_add(crc, packet->type);

    for (uint8_t i = 0; i < packet->length; i++)
    {
        crc = crc16_add(crc, packet->data[i]);
    }

    return crc;
}

/* Shifts give the same byte order on every processor. Copying a whole struct
 * would not: byte order and padding differ between machines. */
static void put_u16(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)(value >> 8);
    bytes[1] = (uint8_t)(value & 0xFF);
}

static uint16_t get_u16(const uint8_t *bytes)
{
    return (uint16_t)((bytes[0] << 8) | bytes[1]);
}

size_t packet_encode(const Packet *packet, uint8_t *buffer, size_t buffer_size)
{
    size_t size = (size_t)packet->length + PACKET_OVERHEAD;

    if (packet->length > PACKET_MAX_DATA || buffer_size < size)
    {
        return 0;
    }

    buffer[0] = PACKET_START;
    buffer[1] = packet->length;
    buffer[2] = packet->type;
    memcpy(&buffer[3], packet->data, packet->length);
    put_u16(&buffer[3 + packet->length], packet_crc(packet));

    return size;
}

void reading_to_packet(const Reading *reading, Packet *packet)
{
    packet->type = PACKET_TYPE_READING;
    packet->length = READING_DATA_SIZE;
    packet->data[0] = reading->device_id;
    put_u16(&packet->data[1], (uint16_t)reading->temperature);
    put_u16(&packet->data[3], reading->pressure);
    packet->data[5] = reading->status;
}

bool reading_from_packet(const Packet *packet, Reading *reading)
{
    if (packet->type != PACKET_TYPE_READING || packet->length != READING_DATA_SIZE)
    {
        return false;
    }

    reading->device_id = packet->data[0];
    reading->temperature = (int16_t)get_u16(&packet->data[1]);
    reading->pressure = get_u16(&packet->data[3]);
    reading->status = packet->data[5];
    return true;
}

void reply_to_packet(uint8_t code, Packet *packet)
{
    packet->type = PACKET_TYPE_REPLY;
    packet->length = REPLY_DATA_SIZE;
    packet->data[0] = code;
}

bool reply_from_packet(const Packet *packet, uint8_t *code)
{
    if (packet->type != PACKET_TYPE_REPLY || packet->length != REPLY_DATA_SIZE)
    {
        return false;
    }

    *code = packet->data[0];
    return true;
}

void parser_init(PacketParser *parser)
{
    memset(parser, 0, sizeof(*parser));
    parser->state = PARSER_WAIT_START;
}

ParseResult parser_feed(PacketParser *parser, uint8_t byte)
{
    switch (parser->state)
    {
    case PARSER_WAIT_START:
        if (byte == PACKET_START)
        {
            parser->state = PARSER_LENGTH;
        }
        return PARSE_IN_PROGRESS;

    case PARSER_LENGTH:
        if (byte > PACKET_MAX_DATA)
        {
            /* This byte may itself be the start of the real packet. */
            parser->state = (byte == PACKET_START) ? PARSER_LENGTH : PARSER_WAIT_START;
            return PARSE_ERROR;
        }
        parser->packet.length = byte;
        parser->received = 0;
        parser->state = PARSER_TYPE;
        return PARSE_IN_PROGRESS;

    case PARSER_TYPE:
        parser->packet.type = byte;
        parser->state = (parser->packet.length > 0) ? PARSER_DATA : PARSER_CRC_HIGH;
        return PARSE_IN_PROGRESS;

    case PARSER_DATA:
        parser->packet.data[parser->received] = byte;
        parser->received++;
        if (parser->received == parser->packet.length)
        {
            parser->state = PARSER_CRC_HIGH;
        }
        return PARSE_IN_PROGRESS;

    case PARSER_CRC_HIGH:
        parser->crc = (uint16_t)(byte << 8);
        parser->state = PARSER_CRC_LOW;
        return PARSE_IN_PROGRESS;

    case PARSER_CRC_LOW:
        parser->crc = (uint16_t)(parser->crc | byte);
        parser->state = PARSER_WAIT_START;
        return (parser->crc == packet_crc(&parser->packet)) ? PARSE_PACKET_READY
                                                            : PARSE_ERROR;
    }

    /* Only reached if the state was corrupted. */
    parser_init(parser);
    return PARSE_ERROR;
}
