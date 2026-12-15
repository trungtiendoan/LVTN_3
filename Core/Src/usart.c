/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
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
/* Includes ------------------------------------------------------------------*/
#include "usart.h"

/* USER CODE BEGIN 0 */
#include "string.h"
#include "stdio.h"
#include <stdlib.h>
#include <limits.h>
#include <jsmn.h>
uint8_t uart1Buff[512]={0};
volatile uint8_t receive = 0;
volatile uint8_t receive_plus = 0;
uint8_t buff[512] = {0};
volatile uint8_t subrecv_flag = 0;
uint8_t subBuff[512] = {0};

MQTT_Command_t mqtt_command = {0};
/* USER CODE END 0 */

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
DMA_HandleTypeDef hdma_usart1_rx;

/* USART1 init function */

void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */
	HAL_UARTEx_ReceiveToIdle_DMA(&huart1, buff, sizeof(buff));
//  HAL_UART_Receive_DMA(&huart1, buff, sizeof(buff));

  /* USER CODE END USART1_Init 2 */

}
/* USART2 init function */

void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspInit 0 */

  /* USER CODE END USART1_MspInit 0 */
    /* USART1 clock enable */
    __HAL_RCC_USART1_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* USART1 DMA Init */
    /* USART1_RX Init */
    hdma_usart1_rx.Instance = DMA2_Stream2;
    hdma_usart1_rx.Init.Channel = DMA_CHANNEL_4;
    hdma_usart1_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_usart1_rx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_usart1_rx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_usart1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart1_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_usart1_rx.Init.Mode = DMA_NORMAL;
    hdma_usart1_rx.Init.Priority = DMA_PRIORITY_LOW;
    hdma_usart1_rx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&hdma_usart1_rx) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_LINKDMA(uartHandle,hdmarx,hdma_usart1_rx);

    /* USART1 interrupt Init */
    HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
  /* USER CODE BEGIN USART1_MspInit 1 */
  /* USER CODE END USART1_MspInit 1 */
  }
  else if(uartHandle->Instance==USART2)
  {
  /* USER CODE BEGIN USART2_MspInit 0 */

  /* USER CODE END USART2_MspInit 0 */
    /* USART2 clock enable */
    __HAL_RCC_USART2_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN USART2_MspInit 1 */

  /* USER CODE END USART2_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{

  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspDeInit 0 */

  /* USER CODE END USART1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART1_CLK_DISABLE();

    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9|GPIO_PIN_10);

    /* USART1 DMA DeInit */
    HAL_DMA_DeInit(uartHandle->hdmarx);

    /* USART1 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USART1_IRQn);
  /* USER CODE BEGIN USART1_MspDeInit 1 */

  /* USER CODE END USART1_MspDeInit 1 */
  }
  else if(uartHandle->Instance==USART2)
  {
  /* USER CODE BEGIN USART2_MspDeInit 0 */

  /* USER CODE END USART2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART2_CLK_DISABLE();

    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_2|GPIO_PIN_3);

  /* USER CODE BEGIN USART2_MspDeInit 1 */

  /* USER CODE END USART2_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */


/* Trả về token tiếp theo sau toàn bộ subtree */
static int JSON_NextToken(jsmntok_t *tokens,
                          int count,
                          int index)
{
    int i = index + 1;

    while (i < count && tokens[i].start < tokens[index].end)
    {
        i++;
    }

    return i;
}

/* So sánh nội dung string token với key */
static uint8_t JSON_TokenEqual(const char *json,
                               jsmntok_t *token,
                               const char *str)
{
    size_t len = strlen(str);

    return (token->type == JSMN_STRING &&
            (size_t)(token->end - token->start) == len &&
            memcmp(json + token->start, str, len) == 0);
}

/* Tìm value theo tên key trong object */
static int JSON_FindKey(const char *json,
                        jsmntok_t *tokens,
                        int count,
                        int object_index,
                        const char *key)
{
    if (object_index < 0 ||
        object_index >= count ||
        tokens[object_index].type != JSMN_OBJECT)
    {
        return -1;
    }

    int object_end = JSON_NextToken(tokens, count, object_index);

    int i = object_index + 1;

    while (i < object_end)
    {
        int value_index = i + 1;

        if (value_index >= object_end)
            return -1;

        if (JSON_TokenEqual(json, &tokens[i], key))
            return value_index;

        i = JSON_NextToken(tokens, count, value_index);
    }

    return -1;
}

/* Copy string token vào buffer */
static uint8_t JSON_CopyString(const char *json,
                               jsmntok_t *token,
                               char *dest,
                               size_t dest_size)
{
    if (token->type != JSMN_STRING)
        return 0;

    size_t len = token->end - token->start;

    if (len >= dest_size)
        return 0;

    memcpy(dest, json + token->start, len);
    dest[len] = '\0';

    return 1;
}

/* Đọc số nguyên không dấu */
static uint8_t JSON_ReadUInt(const char *json,
                             jsmntok_t *token,
                             uint32_t *value)
{
    if (token->type != JSMN_PRIMITIVE)
        return 0;

    uint32_t result = 0;

    if (token->start >= token->end)
        return 0;

    for (int i = token->start; i < token->end; i++)
    {
        char c = json[i];

        if (c < '0' || c > '9')
            return 0;

        uint8_t digit = c - '0';

        if (result > (UINT32_MAX - digit) / 10)
            return 0;

        result = result * 10 + digit;
    }

    *value = result;
    return 1;
}

void MQTT_ParseCommand(char *json)
{
    jsmn_parser parser;
    jsmntok_t tokens[32];

    int count;
    int command_id_idx;
    int cid_idx;
    int command_idx;
    int parameters_idx;
    int channel_idx;
    int state_idx;

    uint32_t cid_temp;
    uint32_t channel_temp;

    memset(&mqtt_command, 0, sizeof(mqtt_command));

    if (json == NULL)
        return;
    char *json_start = strchr(json, '{');

    if (json_start == NULL)
        return;
    /* Phân tích JSON */
    jsmn_init(&parser);

    count = jsmn_parse(&parser,
    				json_start,
                       strlen(json),
                       tokens,
                       32);

    if (count <= 0)
        return;

    /* Root phải là object */
    if (tokens[0].type != JSMN_OBJECT)
        return;

    /* Tìm các trường cấp ngoài */
    command_id_idx = JSON_FindKey(json_start, tokens, count, 0,
                                  "command_id");

    cid_idx = JSON_FindKey(json_start, tokens, count, 0,
                           "cid");

    command_idx = JSON_FindKey(json_start, tokens, count, 0,
                               "command");

    parameters_idx = JSON_FindKey(json_start, tokens, count, 0,
                                  "parameters");

    if (command_id_idx < 0 ||
        cid_idx < 0 ||
        command_idx < 0 ||
        parameters_idx < 0)
        return;

    /* Kiểm tra parameters là object */
    if (tokens[parameters_idx].type != JSMN_OBJECT)
        return;

    /* Tìm các trường bên trong parameters */
    channel_idx = JSON_FindKey(json_start, tokens, count,
                               parameters_idx, "channel");

    state_idx = JSON_FindKey(json_start, tokens, count,
                             parameters_idx, "state");

    if (channel_idx < 0 || state_idx < 0)
        return;

    /* Đọc command_id */
    if (!JSON_CopyString(json_start, &tokens[command_id_idx],
                         mqtt_command.command_id,
                         sizeof(mqtt_command.command_id)))
        return;

    /* Đọc command */
    if (!JSON_CopyString(json_start, &tokens[command_idx],
                         mqtt_command.command,
                         sizeof(mqtt_command.command)))
        return;

    /* Đọc cid */
    if (!JSON_ReadUInt(json_start, &tokens[cid_idx], &cid_temp))
        return;

    /* Đọc channel */
    if (!JSON_ReadUInt(json_start, &tokens[channel_idx], &channel_temp))
        return;

    if (channel_temp > UINT8_MAX)
        return;

    /* Đọc state */
    if (tokens[state_idx].type != JSMN_PRIMITIVE)
        return;

    if (tokens[state_idx].end - tokens[state_idx].start == 4 &&
        memcmp(json_start + tokens[state_idx].start, "true", 4) == 0)
    {
        mqtt_command.state = 1;
    }
    else if (tokens[state_idx].end - tokens[state_idx].start == 5 &&
             memcmp(json_start + tokens[state_idx].start, "false", 5) == 0)
    {
        mqtt_command.state = 0;
    }
    else
    {
        return;
    }

    /* Lưu dữ liệu */
    mqtt_command.cid = cid_temp;
    mqtt_command.channel = (uint8_t)channel_temp;

    /* Đánh dấu lệnh hợp lệ */
    mqtt_command.valid = 1;
}

uint8_t * Get_uart_buff(uint8_t * out, uint16_t size)
{
	strncat(out, uart1Buff, size);
	memset(uart1Buff, 0, sizeof(uart1Buff));
	return uart1Buff;
}
uint8_t * Get_uart_subbuff(uint8_t * out, uint16_t size)
{
	if(receive_plus == 1 )
	{
		strncat(out, subBuff, size);
		memset(subBuff, 0, sizeof(subBuff));
		receive_plus = 0;
		return subBuff;
	}

}

int _wait_usart(uint32_t timeout)
{
	int ret = 0;
	uint16_t stick = HAL_GetTick();
	while(receive == 0)
	{
		if(HAL_GetTick()- stick > timeout){
			ret = -1;
			receive = 0;
			break;
		}
	}
	receive = 0;
	return ret;
}

int _write_ringbuff(uint8_t* buff, uint8_t * data, uint16_t size)
{
	memset(buff, 0, 512);
	memcpy(buff, data, size);
	return 0;
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	if(huart->Instance == huart1.Instance && huart->RxEventType == HAL_UART_RXEVENT_IDLE)
	{
		if(huart->pRxBuffPtr[0] == '+' && huart->pRxBuffPtr[8] == 'R' && huart->pRxBuffPtr[9] == 'E' && huart->pRxBuffPtr[10] == 'C')
		{
			_write_ringbuff(subBuff, huart->pRxBuffPtr, Size);
			receive_plus= 1;
		}
		else
		{
			_write_ringbuff(uart1Buff, huart->pRxBuffPtr, Size);
			receive = 1;

		}
		HAL_UARTEx_ReceiveToIdle_DMA(&huart1, buff, sizeof(buff));
	}
}
int _log( char* data )
{
	char out[256] = {0};
	sprintf(out, "%s\r\n", data);
//    HAL_UART_Transmit_IT(&huart2, out, strlen(out));
    HAL_UART_Transmit(&huart2, out,  strlen(out), 1000);
     return 0;
}
uint8_t payload[256]={0};
void decode_scan(uint8_t *data,uint8_t * data_out)
{
	for (int i = 0; i < strlen(data)/2; ++i) {
		sscanf(data+i*2,"%02X",&data_out[i]);
	}
}
void decode_large(uint8_t *payload, uint8_t *payload_out, float* temperature, float *humidity, float *lux, uint8_t *packed_length)
{
	decode_scan(payload, payload_out);
	memcpy(temperature, &payload_out[4], sizeof(float));
	memcpy(humidity, &payload_out[10], sizeof(float));
	memcpy(lux, &payload_out[16], sizeof(float));
	*packed_length = payload_out[1];
}
void copy_paste(uint8_t *data,uint8_t * data_small,uint8_t size_small)
{
	memcpy(data, data_small, size_small);
}

uint8_t endcode(char *payload, uint32_t size, char *data , uint32_t length)
{
		uint8_t temp[256];
		uint8_t cmt = 1;
		for (int i = 0; i < length; ++i) {
			snprintf(&temp[i*2], size, "%02X", data[i]);
		}

		snprintf(&payload[0], size, "%02X",cmt);
		snprintf(&payload[2], size, "%02X", length);
		copy_paste(&payload[4], temp, strlen(temp));
		return 127;
}

uint8_t packet_sensor(float* data_raw, uint8_t length, uint8_t * data)
{


	static volatile uint8_t seri = 1;
	uint8_t data_length = 0;
	uint8_t command = 1;
	uint8_t temp[4] = {0};
	data[0] = command | seri << 1;
	data[1] = length;
	memcpy(&data[2], data_raw, 4);
	seri++;
	return data_length = 2+length;

}
void packet_large(float * data_raw, uint8_t * data_large, uint8_t* size)
{
	uint8_t data[256];
	uint8_t length = 0;
	length = packet_sensor(data_raw, 4, data);
	copy_paste(&data_large[*size], data, length);
	*size += length;
}
void packet_humidity(float* data_raw, uint8_t * data_large, uint8_t* size)
{
	packet_large(data_raw, data_large, size);
}
void packet_lux(float* data_raw, uint8_t * data_large, uint8_t* size)
{
	packet_large(data_raw, data_large, size);
}
void packet_temper(float* data_raw, uint8_t * data_large, uint8_t* size)
{
	packet_large(data_raw, data_large, size);
}
/* USER CODE END 1 */

