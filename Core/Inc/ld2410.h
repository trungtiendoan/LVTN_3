#ifndef LD2410_H_
#define LD2410_H_

#include "main.h"

#define LD2410_UART_BAUDRATE        256000U
#define LD2410_FRAME_HEADER_SIZE    4U
#define LD2410_FRAME_LENGTH_SIZE    2U
#define LD2410_FRAME_FOOTER_SIZE    4U
#define LD2410_FRAME_OVERHEAD       (LD2410_FRAME_HEADER_SIZE + LD2410_FRAME_LENGTH_SIZE + LD2410_FRAME_FOOTER_SIZE)
#define LD2410_NORMAL_PAYLOAD_LEN   13U
#define LD2410_ENGINEERING_PAYLOAD_LEN 35U
#define LD2410_MAX_FRAME_LENGTH     (LD2410_ENGINEERING_PAYLOAD_LEN + LD2410_FRAME_OVERHEAD)
#define LD2410_TOTAL_GATES          9U

#define LD2410_DATA_TYPE_ENGINEERING 0x01U
#define LD2410_DATA_TYPE_NORMAL      0x02U

typedef enum {
    LD2410_OK = 0,
    LD2410_ERROR = 1,
    LD2410_ERROR_TIMEOUT,
    LD2410_ERROR_INVALID_ARG,
    LD2410_ERROR_INVALID_FRAME
} LD2410_STATUS;

typedef enum {
    LD2410_TARGET_NONE = 0,
    LD2410_TARGET_MOVING = 1,
    LD2410_TARGET_STILL = 2,
    LD2410_TARGET_MOVING_AND_STILL = 3
} LD2410_TargetState;

typedef struct {
    LD2410_TargetState target_state;
    uint16_t moving_distance_cm;
    uint8_t moving_energy;
    uint16_t still_distance_cm;
    uint8_t still_energy;
    uint16_t detection_distance_cm;
    uint8_t engineering_mode;
    uint8_t moving_distance_gate;
    uint8_t still_distance_gate;
    uint8_t moving_gate_energy[LD2410_TOTAL_GATES];
    uint8_t still_gate_energy[LD2410_TOTAL_GATES];
    uint8_t light;
    uint8_t out_pin;
} LD2410_Data;

LD2410_STATUS LD2410_Init(UART_HandleTypeDef *huart);
LD2410_STATUS LD2410_Read(LD2410_Data *data, uint32_t timeout_ms);
LD2410_STATUS LD2410_ParseFrame(const uint8_t *frame, uint16_t frame_length, LD2410_Data *data);

#endif /* LD2410_H_ */
