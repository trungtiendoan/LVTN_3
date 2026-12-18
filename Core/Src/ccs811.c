#include "ccs811.h"
#include <stddef.h>

#define CCS811_TIMEOUT_MS 100U

static I2C_HandleTypeDef *ccs811_i2c;

static CCS811_STATUS CCS811_WriteRegister(uint8_t reg, const uint8_t *data, uint16_t length)
{
    if (HAL_I2C_Mem_Write(ccs811_i2c, CCS811_ADDRESS << 1, reg,
                          I2C_MEMADD_SIZE_8BIT, (uint8_t *)data, length,
                          CCS811_TIMEOUT_MS) == HAL_OK)
    {
        return CCS811_OK;
    }
    return CCS811_ERROR;
}

static CCS811_STATUS CCS811_ReadRegister(uint8_t reg, uint8_t *data, uint16_t length)
{
    if (HAL_I2C_Mem_Read(ccs811_i2c, CCS811_ADDRESS << 1, reg,
                         I2C_MEMADD_SIZE_8BIT, data, length,
                         CCS811_TIMEOUT_MS) == HAL_OK)
    {
        return CCS811_OK;
    }
    return CCS811_ERROR;
}

CCS811_STATUS CCS811_Reset(void)
{
    const uint8_t sequence[4] = {0x11, 0xE5, 0x72, 0x8A};

    if (ccs811_i2c == NULL)
        return CCS811_ERROR;

    return CCS811_WriteRegister(CCS811_REG_SW_RESET, sequence, sizeof(sequence));
}

CCS811_STATUS CCS811_ReadStatus(uint8_t *status)
{
    if (ccs811_i2c == NULL || status == NULL)
        return CCS811_ERROR;

    return CCS811_ReadRegister(CCS811_REG_STATUS, status, 1);
}

CCS811_STATUS CCS811_SetMode(ccs811_drive_mode mode)
{
    uint8_t value;

    if (ccs811_i2c == NULL)
        return CCS811_ERROR;
    if (mode > CCS811_MODE_250MS)
        return CCS811_ERROR_INVALID_ARG;

    value = (uint8_t)((uint8_t)mode << 4);
    return CCS811_WriteRegister(CCS811_REG_MEAS_MODE, &value, 1);
}

CCS811_STATUS CCS811_SetEnvironmentalData(float humidity, float temperature)
{
    uint8_t data[4];
    uint16_t hum_conv;
    uint16_t temp_conv;

    if (ccs811_i2c == NULL)
        return CCS811_ERROR;
    if (humidity < 0.0f || humidity > 100.0f || temperature < -25.0f || temperature > 50.0f)
        return CCS811_ERROR_INVALID_ARG;

    hum_conv = (uint16_t)(humidity * 512.0f + 0.5f);
    temp_conv = (uint16_t)((temperature + 25.0f) * 512.0f + 0.5f);

    data[0] = (uint8_t)(hum_conv >> 8);
    data[1] = (uint8_t)(hum_conv & 0xFF);
    data[2] = (uint8_t)(temp_conv >> 8);
    data[3] = (uint8_t)(temp_conv & 0xFF);

    return CCS811_WriteRegister(CCS811_REG_ENV_DATA, data, sizeof(data));
}

CCS811_STATUS CCS811_DataReady(uint8_t *ready)
{
    uint8_t status;
    CCS811_STATUS ret;

    if (ready == NULL)
        return CCS811_ERROR_INVALID_ARG;

    ret = CCS811_ReadStatus(&status);
    if (ret != CCS811_OK)
        return ret;

    *ready = (status & CCS811_STATUS_DATA_READY) != 0;
    return CCS811_OK;
}

CCS811_STATUS CCS811_ReadData(CCS811_Data *data)
{
    uint8_t raw[4];
    CCS811_STATUS ret;

    if (ccs811_i2c == NULL || data == NULL)
        return CCS811_ERROR;

    ret = CCS811_ReadStatus(&data->status);
    if (ret != CCS811_OK)
        return ret;

    data->error_id = 0;
    if (data->status & CCS811_STATUS_ERROR)
    {
        CCS811_ReadError(&data->error_id);
        return CCS811_ERROR;
    }
    if (!(data->status & CCS811_STATUS_DATA_READY))
        return CCS811_ERROR_NOT_READY;

    ret = CCS811_ReadRegister(CCS811_REG_ALG_RESULT, raw, sizeof(raw));
    if (ret != CCS811_OK)
        return ret;

    data->eco2 = ((uint16_t)raw[0] << 8) | raw[1];
    data->tvoc = ((uint16_t)raw[2] << 8) | raw[3];
    return CCS811_OK;
}

CCS811_STATUS CCS811_ReadError(uint8_t *error_id)
{
    if (ccs811_i2c == NULL || error_id == NULL)
        return CCS811_ERROR;

    return CCS811_ReadRegister(CCS811_REG_ERROR_ID, error_id, 1);
}

CCS811_STATUS CCS811_ReadBaseline(uint16_t *baseline)
{
    uint8_t raw[2];
    CCS811_STATUS ret;

    if (ccs811_i2c == NULL || baseline == NULL)
        return CCS811_ERROR;

    ret = CCS811_ReadRegister(CCS811_REG_BASELINE, raw, sizeof(raw));
    if (ret != CCS811_OK)
        return ret;

    *baseline = ((uint16_t)raw[0] << 8) | raw[1];
    return CCS811_OK;
}

CCS811_STATUS CCS811_WriteBaseline(uint16_t baseline)
{
    uint8_t raw[2];

    if (ccs811_i2c == NULL)
        return CCS811_ERROR;

    raw[0] = (uint8_t)(baseline >> 8);
    raw[1] = (uint8_t)(baseline & 0xFF);
    return CCS811_WriteRegister(CCS811_REG_BASELINE, raw, sizeof(raw));
}

CCS811_STATUS CCS811_Init(I2C_HandleTypeDef *hi2c)
{
    uint8_t value;
    CCS811_STATUS ret;

    if (hi2c == NULL)
        return CCS811_ERROR;

    ccs811_i2c = hi2c;

    ret = CCS811_ReadRegister(CCS811_REG_HW_ID, &value, 1);
    if (ret != CCS811_OK)
        return ret;
    if (value != CCS811_HW_ID_VALUE)
        return CCS811_ERROR_HW_ID;

    ret = CCS811_Reset();
    if (ret != CCS811_OK)
        return ret;
    HAL_Delay(100);

    ret = CCS811_ReadStatus(&value);
    if (ret != CCS811_OK)
        return ret;
    if (value & CCS811_STATUS_ERROR)
        return CCS811_ERROR;
    if (!(value & CCS811_STATUS_APP_VALID))
        return CCS811_ERROR;

    if (!(value & CCS811_STATUS_FW_MODE))
    {
        uint8_t app_start = CCS811_REG_APP_START;
        if (HAL_I2C_Master_Transmit(ccs811_i2c, CCS811_ADDRESS << 1, &app_start, 1,
                                    CCS811_TIMEOUT_MS) != HAL_OK)
            return CCS811_ERROR;
        HAL_Delay(100);

        ret = CCS811_ReadStatus(&value);
        if (ret != CCS811_OK || (value & CCS811_STATUS_ERROR) ||
            !(value & CCS811_STATUS_FW_MODE))
            return CCS811_ERROR;
    }

    return CCS811_SetMode(CCS811_MODE_10SEC);
}
