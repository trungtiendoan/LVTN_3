#ifndef CCS811_H_
#define CCS811_H_

#include "main.h"

#define CCS811_ADDRESS          0x5A
#define CCS811_HW_ID_VALUE      0x81

#define CCS811_REG_STATUS       0x00
#define CCS811_REG_MEAS_MODE    0x01
#define CCS811_REG_ALG_RESULT   0x02
#define CCS811_REG_RAW_DATA     0x03
#define CCS811_REG_ENV_DATA     0x05
#define CCS811_REG_BASELINE     0x11
#define CCS811_REG_HW_ID        0x20
#define CCS811_REG_ERROR_ID     0xE0
#define CCS811_REG_APP_START    0xF4
#define CCS811_REG_SW_RESET     0xFF

#define CCS811_STATUS_ERROR     0x01
#define CCS811_STATUS_DATA_READY 0x08
#define CCS811_STATUS_APP_VALID 0x10
#define CCS811_STATUS_FW_MODE   0x80

typedef enum {
    CCS811_OK = 0,
    CCS811_ERROR = 1,
    CCS811_ERROR_NOT_READY,
    CCS811_ERROR_INVALID_ARG,
    CCS811_ERROR_HW_ID
} CCS811_STATUS;

typedef enum {
    CCS811_MODE_IDLE = 0,
    CCS811_MODE_1SEC = 1,
    CCS811_MODE_10SEC = 2,
    CCS811_MODE_60SEC = 3,
    CCS811_MODE_250MS = 4
} ccs811_drive_mode;

typedef struct {
    uint16_t eco2;
    uint16_t tvoc;
    uint8_t status;
    uint8_t error_id;
} CCS811_Data;

CCS811_STATUS CCS811_Init(I2C_HandleTypeDef *hi2c);
CCS811_STATUS CCS811_Reset(void);
CCS811_STATUS CCS811_ReadStatus(uint8_t *status);
CCS811_STATUS CCS811_SetMode(ccs811_drive_mode mode);
CCS811_STATUS CCS811_SetEnvironmentalData(float humidity, float temperature);
CCS811_STATUS CCS811_DataReady(uint8_t *ready);
CCS811_STATUS CCS811_ReadData(CCS811_Data *data);
CCS811_STATUS CCS811_ReadError(uint8_t *error_id);
CCS811_STATUS CCS811_ReadBaseline(uint16_t *baseline);
CCS811_STATUS CCS811_WriteBaseline(uint16_t baseline);

#endif /* CCS811_H_ */
