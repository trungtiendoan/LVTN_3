/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.h
  * @brief   This file contains all the function prototypes for
  *          the usart.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USART_H__
#define __USART_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern UART_HandleTypeDef huart1;

extern UART_HandleTypeDef huart2;

extern UART_HandleTypeDef huart6;

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

void MX_USART1_UART_Init(void);
void MX_USART2_UART_Init(void);
void MX_USART6_UART_Init(void);

/* USER CODE BEGIN Prototypes */

typedef struct
{
    char command_id[40];
    uint32_t cid;
    char command[20];
    uint8_t channel;
    uint8_t state;
    uint8_t level;
    float on_threshold;
    float off_threshold;
    uint8_t enabled;
    char source_uid[24];
    char source_field[32];
    uint8_t schedule_count;
    uint8_t valid;
} MQTT_Command_t;

extern MQTT_Command_t mqtt_command;
int MQTT_ParseCommand(const char *json, uint32_t* cid);
uint8_t * Get_uart_buff(uint8_t * out, uint16_t size);
int _wait_usart( uint32_t timeout);
uint8_t subrecv_flag_function(void);
uint8_t * Get_uart_subbuff(uint8_t * out, uint16_t size);
void packet_temper(float* data_raw, uint8_t * data_large, uint8_t* size);
void packet_humidity(float* data_raw, uint8_t * data_large, uint8_t* size);
void packet_lux(float* data_raw, uint8_t * data_large, uint8_t* size);
uint8_t endcode(char *payload, uint32_t size, char *data,  uint32_t length);
void decode_large(uint8_t *payload, uint8_t *payload_out, float* a, float *b, float *c, uint8_t *packed_length);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __USART_H__ */

