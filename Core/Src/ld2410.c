#include "ld2410.h"
#include <stddef.h>
#include <string.h>

static const uint8_t LD2410_HEADER[LD2410_FRAME_HEADER_SIZE] = {0xF4, 0xF3, 0xF2, 0xF1};
static const uint8_t LD2410_FOOTER[LD2410_FRAME_FOOTER_SIZE] = {0xF8, 0xF7, 0xF6, 0xF5};

static UART_HandleTypeDef *ld2410_uart;

static uint16_t LD2410_ReadU16LE(const uint8_t *data)
{
    return ((uint16_t)data[1] << 8) | data[0];
}

static LD2410_STATUS LD2410_ReceiveByte(uint8_t *byte, uint32_t timeout_ms, uint32_t start)
{
    uint32_t elapsed = HAL_GetTick() - start;

    if (elapsed >= timeout_ms)
        return LD2410_ERROR_TIMEOUT;

    if (HAL_UART_Receive(ld2410_uart, byte, 1, timeout_ms - elapsed) != HAL_OK)
        return LD2410_ERROR_TIMEOUT;

    return LD2410_OK;
}

LD2410_STATUS LD2410_Init(UART_HandleTypeDef *huart)
{
    if (huart == NULL)
        return LD2410_ERROR_INVALID_ARG;

    ld2410_uart = huart;
    return LD2410_OK;
}

LD2410_STATUS LD2410_ParseFrame(const uint8_t *frame, uint16_t frame_length, LD2410_Data *data)
{
    const uint8_t *payload;
    uint16_t payload_length;
    uint8_t data_type;

    if (frame == NULL || data == NULL)
        return LD2410_ERROR_INVALID_ARG;
    if (frame_length < LD2410_FRAME_OVERHEAD)
        return LD2410_ERROR_INVALID_FRAME;
    if (memcmp(frame, LD2410_HEADER, LD2410_FRAME_HEADER_SIZE) != 0)
        return LD2410_ERROR_INVALID_FRAME;

    payload_length = LD2410_ReadU16LE(&frame[LD2410_FRAME_HEADER_SIZE]);
    if (payload_length < LD2410_NORMAL_PAYLOAD_LEN ||
        payload_length > LD2410_ENGINEERING_PAYLOAD_LEN)
        return LD2410_ERROR_INVALID_FRAME;
    if (frame_length != (uint16_t)(payload_length + LD2410_FRAME_OVERHEAD))
        return LD2410_ERROR_INVALID_FRAME;

    payload = &frame[LD2410_FRAME_HEADER_SIZE + LD2410_FRAME_LENGTH_SIZE];
    if (memcmp(payload + payload_length, LD2410_FOOTER, LD2410_FRAME_FOOTER_SIZE) != 0)
        return LD2410_ERROR_INVALID_FRAME;

    data_type = payload[0];
    if (data_type != LD2410_DATA_TYPE_NORMAL &&
        data_type != LD2410_DATA_TYPE_ENGINEERING)
        return LD2410_ERROR_INVALID_FRAME;
    if (data_type == LD2410_DATA_TYPE_ENGINEERING &&
        payload_length < LD2410_ENGINEERING_PAYLOAD_LEN)
        return LD2410_ERROR_INVALID_FRAME;
    if (payload[1] != 0xAA || payload[payload_length - 2] != 0x55 ||
        payload[payload_length - 1] != 0x00)
        return LD2410_ERROR_INVALID_FRAME;

    memset(data, 0, sizeof(*data));
    data->target_state = (LD2410_TargetState)payload[2];
    data->moving_distance_cm = LD2410_ReadU16LE(&payload[3]);
    data->moving_energy = payload[5];
    data->still_distance_cm = LD2410_ReadU16LE(&payload[6]);
    data->still_energy = payload[8];
    data->detection_distance_cm = LD2410_ReadU16LE(&payload[9]);
    data->engineering_mode = data_type == LD2410_DATA_TYPE_ENGINEERING;

    if (data->engineering_mode)
    {
        data->moving_distance_gate = payload[11];
        data->still_distance_gate = payload[12];
        memcpy(data->moving_gate_energy, &payload[13], LD2410_TOTAL_GATES);
        memcpy(data->still_gate_energy, &payload[22], LD2410_TOTAL_GATES);
        data->light = payload[31];
        data->out_pin = payload[32];
    }

    return LD2410_OK;
}

LD2410_STATUS LD2410_Read(LD2410_Data *data, uint32_t timeout_ms)
{
    uint8_t frame[LD2410_MAX_FRAME_LENGTH];
    uint16_t payload_length = 0;
    uint16_t frame_length = 0;
    uint16_t frame_index = 0;
    uint8_t header_index = 0;
    uint8_t byte;
    uint32_t start;
    LD2410_STATUS ret;

    if (ld2410_uart == NULL || data == NULL)
        return LD2410_ERROR_INVALID_ARG;

    start = HAL_GetTick();

    while (1)
    {
        ret = LD2410_ReceiveByte(&byte, timeout_ms, start);
        if (ret != LD2410_OK)
            return ret;

        if (frame_index < LD2410_FRAME_HEADER_SIZE)
        {
            if (byte == LD2410_HEADER[header_index])
            {
                frame[header_index] = byte;
                header_index++;
                frame_index = header_index;
            }
            else if (byte == LD2410_HEADER[0])
            {
                frame[0] = byte;
                header_index = 1;
                frame_index = 1;
            }
            else
            {
                header_index = 0;
                frame_index = 0;
            }
            continue;
        }

        frame[frame_index++] = byte;

        if (frame_index == (LD2410_FRAME_HEADER_SIZE + LD2410_FRAME_LENGTH_SIZE))
        {
            payload_length = LD2410_ReadU16LE(&frame[LD2410_FRAME_HEADER_SIZE]);
            if (payload_length < LD2410_NORMAL_PAYLOAD_LEN ||
                payload_length > LD2410_ENGINEERING_PAYLOAD_LEN)
            {
                header_index = 0;
                frame_index = 0;
                continue;
            }
            frame_length = payload_length + LD2410_FRAME_OVERHEAD;
        }

        if (frame_length != 0 && frame_index == frame_length)
        {
            if (LD2410_ParseFrame(frame, frame_length, data) == LD2410_OK)
                return LD2410_OK;

            header_index = 0;
            frame_index = 0;
            frame_length = 0;
        }
    }
}
