#include "comm_parser.h"

#include "comm_frame.h"

#include <stddef.h>

void comm_parser_init(comm_parser_t *self, uint32_t now_ms)
{
    if (self == NULL)
    {
        return;
    }

    self->state = COMM_PARSER_WAIT_MAGIC0;
    self->index = 0U;
    self->expected = 0U;
    self->last_byte_ms = now_ms;
    self->dropped_frames = 0U;
    self->accepted_frames = 0U;
}

void comm_parser_reset(comm_parser_t *self)
{
    if (self == NULL)
    {
        return;
    }

    self->state = COMM_PARSER_WAIT_MAGIC0;
    self->index = 0U;
    self->expected = 0U;
}

static int parser_drop(comm_parser_t *self)
{
    self->dropped_frames++;
    comm_parser_reset(self);
    return -1;
}

int comm_parser_feed(comm_parser_t *self,
                     uint8_t byte,
                     uint32_t now_ms,
                     comm_frame_t *out)
{
    if (self == NULL || out == NULL)
    {
        return 0;
    }

    self->last_byte_ms = now_ms;

    switch (self->state)
    {
    case COMM_PARSER_WAIT_MAGIC0:
        if (byte != COMM_FRAME_MAGIC_0)
        {
            return 0;
        }
        self->frame[0] = byte;
        self->index = 1U;
        self->state = COMM_PARSER_WAIT_MAGIC1;
        return 0;

    case COMM_PARSER_WAIT_MAGIC1:
        if (byte == COMM_FRAME_MAGIC_0)
        {
            /* 0x5A 0x5A ...：第二个 0x5A 视作新的 magic0，避免丢帧。 */
            self->frame[0] = byte;
            self->index = 1U;
            return 0;
        }
        if (byte != COMM_FRAME_MAGIC_1)
        {
            comm_parser_reset(self);
            return 0;
        }
        self->frame[1] = byte;
        self->index = 2U;
        self->state = COMM_PARSER_WAIT_HEADER;
        return 0;

    case COMM_PARSER_WAIT_HEADER:
        self->frame[self->index++] = byte;
        if (self->index < COMM_HEADER_SIZE)
        {
            return 0;
        }
        {
            uint16_t payload_len = (uint16_t)self->frame[COMM_OFF_LENGTH_L]
                                 | ((uint16_t)self->frame[COMM_OFF_LENGTH_H] << 8);

            /* 帧头一次读齐后统一校验；顺序不影响结果，最后还有 CRC 兜底。 */
            if (self->frame[COMM_OFF_VERSION] != COMM_PROTOCOL_VERSION)
            {
                return parser_drop(self);
            }
            if (!comm_type_is_valid(self->frame[COMM_OFF_TYPE]))
            {
                return parser_drop(self);
            }
            if (payload_len > COMM_MAX_PAYLOAD)
            {
                return parser_drop(self);
            }

            self->expected = (uint16_t)(COMM_HEADER_SIZE + payload_len
                                        + COMM_CRC_SIZE);
            self->state = COMM_PARSER_WAIT_PAYLOAD;
        }
        return 0;

    case COMM_PARSER_WAIT_PAYLOAD:
        self->frame[self->index++] = byte;
        if (self->index < self->expected)
        {
            return 0;
        }
        {
            uint16_t received_crc = (uint16_t)self->frame[self->expected - 2U]
                                  | ((uint16_t)self->frame[self->expected - 1U] << 8);
            uint16_t calculated_crc = comm_crc16(&self->frame[COMM_OFF_VERSION],
                                                 self->expected - COMM_OFF_VERSION
                                                 - COMM_CRC_SIZE);

            if (received_crc != calculated_crc)
            {
                return parser_drop(self);
            }

            out->version = self->frame[COMM_OFF_VERSION];
            out->type    = self->frame[COMM_OFF_TYPE];
            out->seq     = self->frame[COMM_OFF_SEQ];
            out->length  = (uint16_t)(self->expected - COMM_HEADER_SIZE
                                      - COMM_CRC_SIZE);
            out->payload = &self->frame[COMM_OFF_PAYLOAD];

            self->accepted_frames++;
            comm_parser_reset(self);
            return 1;
        }

    default:
        comm_parser_reset(self);
        return 0;
    }
}

int comm_parser_check_timeout(comm_parser_t *self, uint32_t now_ms)
{
    if (self == NULL)
    {
        return 0;
    }

    if (self->state == COMM_PARSER_WAIT_MAGIC0)
    {
        return 0;
    }

    /* wrap-around 安全的时间比较。 */
    if ((uint32_t)(now_ms - self->last_byte_ms) > COMM_FRAME_TIMEOUT_MS)
    {
        self->dropped_frames++;
        comm_parser_reset(self);
        return 1;
    }

    return 0;
}

uint32_t comm_parser_dropped(const comm_parser_t *self)
{
    return (self == NULL) ? 0U : self->dropped_frames;
}

uint32_t comm_parser_accepted(const comm_parser_t *self)
{
    return (self == NULL) ? 0U : self->accepted_frames;
}
