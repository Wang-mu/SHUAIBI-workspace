#include "comm_frame.h"

#include <stddef.h>

_Static_assert(COMM_HEADER_SIZE == 7U, "frame header must be 7 bytes");
_Static_assert(COMM_MAX_FRAME_SIZE == 73U, "max frame must be 73 bytes");

uint16_t comm_crc16(const uint8_t *data, uint32_t length)
{
    uint16_t crc = 0xFFFFU;
    uint32_t index;
    uint8_t bit;

    if (data == NULL)
    {
        return 0U;
    }

    for (index = 0U; index < length; index++)
    {
        crc ^= (uint16_t)((uint16_t)data[index] << 8);
        for (bit = 0U; bit < 8U; bit++)
        {
            if ((crc & 0x8000U) != 0U)
            {
                crc = (uint16_t)((crc << 1) ^ 0x1021U);
            }
            else
            {
                crc = (uint16_t)(crc << 1);
            }
        }
    }

    return crc;
}

uint8_t comm_type_is_valid(uint8_t type)
{
    switch (type)
    {
    case COMM_TYPE_HANDSHAKE:
    case COMM_TYPE_CAPABILITY:
    case COMM_TYPE_COMMAND:
    case COMM_TYPE_STATUS:
    case COMM_TYPE_HEARTBEAT:
    case COMM_TYPE_ACK:
    case COMM_TYPE_OTA_BEGIN:
    case COMM_TYPE_OTA_DATA:
    case COMM_TYPE_OTA_END:
    case COMM_TYPE_OTA_ABORT:
        return 1U;
    default:
        return 0U;
    }
}

int comm_frame_build(const comm_frame_t *frame,
                     uint8_t *out,
                     uint32_t out_size,
                     uint32_t *written)
{
    uint32_t total;
    uint16_t crc;
    uint16_t index;

    if (frame == NULL || out == NULL)
    {
        return -1;
    }
    if (frame->length > COMM_MAX_PAYLOAD)
    {
        return -1;
    }
    if ((frame->length > 0U) && (frame->payload == NULL))
    {
        return -1;
    }
    if (!comm_type_is_valid(frame->type))
    {
        return -1;
    }

    total = COMM_HEADER_SIZE + frame->length + COMM_CRC_SIZE;
    if (out_size < total)
    {
        return -1;
    }

    out[COMM_OFF_MAGIC_0]  = COMM_FRAME_MAGIC_0;
    out[COMM_OFF_MAGIC_1]  = COMM_FRAME_MAGIC_1;
    out[COMM_OFF_VERSION]  = COMM_PROTOCOL_VERSION;
    out[COMM_OFF_TYPE]     = frame->type;
    out[COMM_OFF_SEQ]      = frame->seq;
    out[COMM_OFF_LENGTH_L] = (uint8_t)(frame->length & 0xFFU);
    out[COMM_OFF_LENGTH_H] = (uint8_t)(frame->length >> 8);

    for (index = 0U; index < frame->length; index++)
    {
        out[COMM_OFF_PAYLOAD + index] = frame->payload[index];
    }

    /* CRC 覆盖 version..payload，不含 magic 与自身。 */
    crc = comm_crc16(&out[COMM_OFF_VERSION],
                     total - COMM_OFF_VERSION - COMM_CRC_SIZE);
    out[total - 2U] = (uint8_t)(crc & 0xFFU);
    out[total - 1U] = (uint8_t)(crc >> 8);

    if (written != NULL)
    {
        *written = total;
    }

    return 0;
}

int comm_tlv_find(const uint8_t *payload,
                  uint16_t payload_len,
                  uint8_t type,
                  const uint8_t **value,
                  uint8_t *value_len)
{
    uint16_t offset = 0U;

    if (payload == NULL || value == NULL || value_len == NULL)
    {
        return -1;
    }

    while ((offset + 2U) <= payload_len)
    {
        uint8_t item_type = payload[offset];
        uint8_t item_len  = payload[offset + 1U];

        if ((uint16_t)(offset + 2U + item_len) > payload_len)
        {
            return -1; /* TLV 越界，载荷不可信 */
        }
        if (item_type == type)
        {
            *value = &payload[offset + 2U];
            *value_len = item_len;
            return 0;
        }
        offset = (uint16_t)(offset + 2U + item_len);
    }

    return -1;
}

int comm_tlv_append(uint8_t *payload,
                    uint16_t capacity,
                    uint16_t *used,
                    uint8_t type,
                    const uint8_t *value,
                    uint8_t value_len)
{
    uint16_t need;
    uint16_t index;

    if (payload == NULL || used == NULL)
    {
        return -1;
    }
    if ((value_len > 0U) && (value == NULL))
    {
        return -1;
    }

    need = (uint16_t)(2U + value_len);
    if ((uint32_t)(*used + need) > capacity)
    {
        return -1;
    }

    payload[*used]       = type;
    payload[*used + 1U]  = value_len;
    for (index = 0U; index < value_len; index++)
    {
        payload[*used + 2U + index] = value[index];
    }
    *used = (uint16_t)(*used + need);

    return 0;
}

static void tlv_write_le(uint8_t *dst, uint32_t value, uint8_t length)
{
    uint8_t index;

    for (index = 0U; index < length; index++)
    {
        dst[index] = (uint8_t)((value >> (8U * index)) & 0xFFU);
    }
}

static uint32_t tlv_read_le(const uint8_t *src, uint8_t length)
{
    uint32_t value = 0U;
    uint8_t index;

    for (index = 0U; index < length; index++)
    {
        value |= (uint32_t)src[index] << (8U * index);
    }

    return value;
}

int comm_tlv_get_u32(const uint8_t *payload,
                     uint16_t payload_len,
                     uint8_t type,
                     uint32_t *value)
{
    const uint8_t *item = NULL;
    uint8_t item_len = 0U;

    if (value == NULL)
    {
        return -1;
    }
    if (comm_tlv_find(payload, payload_len, type, &item, &item_len) != 0)
    {
        return -1;
    }
    if (item_len != 4U)
    {
        return -1;
    }

    *value = tlv_read_le(item, 4U);
    return 0;
}

int comm_tlv_append_u32(uint8_t *payload,
                        uint16_t capacity,
                        uint16_t *used,
                        uint8_t type,
                        uint32_t value)
{
    uint8_t tmp[4U];

    tlv_write_le(tmp, value, 4U);
    return comm_tlv_append(payload, capacity, used, type, tmp, 4U);
}

int comm_tlv_append_u16(uint8_t *payload,
                        uint16_t capacity,
                        uint16_t *used,
                        uint8_t type,
                        uint16_t value)
{
    uint8_t tmp[2U];

    tlv_write_le(tmp, value, 2U);
    return comm_tlv_append(payload, capacity, used, type, tmp, 2U);
}

int comm_tlv_get_u16(const uint8_t *payload,
                     uint16_t payload_len,
                     uint8_t type,
                     uint16_t *value)
{
    const uint8_t *item = NULL;
    uint8_t item_len = 0U;

    if (value == NULL)
    {
        return -1;
    }
    if (comm_tlv_find(payload, payload_len, type, &item, &item_len) != 0)
    {
        return -1;
    }
    if (item_len != 2U)
    {
        return -1;
    }

    *value = (uint16_t)tlv_read_le(item, 2U);
    return 0;
}
