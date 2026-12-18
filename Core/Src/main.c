/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "rtc.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "string.h"
#include "stdio.h"
#include "sensor.h"
#include "ESP8266.h"
#include "sensirion_common.h"
#include "sensirion_i2c_hal.h"
#include "sht4x_i2c.h"
#include "bh1750.h"
#include "schedule.h"
#include "schedule_storage.h"
#include "threshold.h"
#include "ccs811.h"
#include "ld2410.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
#define REALAY_CHANNEL_1 GPIO_PIN_12
#define REALAY_CHANNEL_2 GPIO_PIN_13
#define REALAY_CHANNEL_3 GPIO_PIN_14
#define REALAY_CHANNEL_4 GPIO_PIN_15
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
#define STM32_UID_BASE 0x1FFF7A10U
#define RELAY_CHANNEL_COUNT 6U
#define RELAY_FLASH_ADDR 0x08060000U
#define RELAY_FLASH_SECTOR FLASH_SECTOR_7
#define RELAY_FLASH_MAGIC 0x524C5953U
#define RELAY_FLASH_VERSION 1U
#define CMD_TOPIC "mydttrung/%s/command"
#define ACK_TOPIC "mydttrung/%s/ack"
#define DATA_TOPIC "mydttrung/%s/data"
#define RELAY_CHANNEL(CHANNEL) (CHANNEL == 1 ? REALAY_CHANNEL_1 : \
							CHANNEL == 2 ? REALAY_CHANNEL_2 : \
							CHANNEL == 3 ? REALAY_CHANNEL_3 : \
							CHANNEL == 4 ? REALAY_CHANNEL_4 : 0)

#define MESSAGE_FORMAT "{\"uid\": \"%s\", %s, \"ts\": %lu}" 
#define RELAY_MESSAGE(CHANNEL, STATE) "\"relay_%d\": %s", CHANNEL, STATE ? "true" : "false"
#define TEMPERATURE_MESSAGE(TEMP) "\"temperature\": %.2f", TEMP
#define HUMIDITY_MESSAGE(HUM) "\"humidity\": %.2f", HUM

typedef struct{
	uint32_t uid[3];
	char topic[80];
	char cmd_topic[80];
	char ack_topic[80];
	char uid_str[25];
}uid_stm32;

uid_stm32 uid_pack = {0};
typedef struct {
	char msg[256];
	char buffer[256];
}send_string;
send_string sensor_string = {0};
char buffer[256];
typedef struct{
	uint32_t demgiay1;
	uint32_t demgiay2;
	uint8_t first_read ;

}time_stick;

typedef  union{ 
	struct{
		uint8_t	 channel1_state;
		uint8_t	 channel2_state;
		uint8_t	 channel3_state;
		uint8_t	 channel4_state;
		uint8_t	 channel5_state;
		uint8_t	 channel6_state;
		uint8_t	 channel1_automation;
		uint8_t	 channel2_automation;
		uint8_t	 channel3_automation;
		uint8_t	 channel4_automation;
		uint8_t  channel5_automation;
		uint8_t  channel6_automation;
		uint8_t  channel1_level;
		uint8_t  channel2_level;
		uint8_t  channel3_level;
		uint8_t  channel4_level;
		uint8_t  channel5_level;
		uint8_t  channel6_level;
	};
	struct
	{
		uint8_t channel_state[6];
		uint8_t channel_automation[6];
		uint8_t channel_level[6];
	};
}relay_t;


relay_t relay_state = {
		.channel1_level = 100,
		.channel2_level = 100,
		.channel3_level = 100,
		.channel4_level = 100,
		.channel5_level = 100,
		.channel6_level = 100
};

typedef struct
{
	uint32_t magic;
	uint32_t version;
	uint32_t checksum;
	relay_t state;
} relay_storage_image_t;

static uint32_t relay_storage_checksum(const uint8_t *data, uint32_t length)
{
	uint32_t checksum = 0;

	for (uint32_t i = 0; i < length; i++)
	{
		checksum = (checksum << 5) | (checksum >> 27);
		checksum ^= data[i];
	}

	return checksum;
}

static uint8_t relay_storage_save(void)
{
	relay_storage_image_t image;
	uint8_t buffer[sizeof(relay_storage_image_t) + 4];
	uint32_t total;
	uint32_t error = 0;
	FLASH_EraseInitTypeDef erase;
	HAL_StatusTypeDef status;

	memset(&image, 0xFF, sizeof(image));
	image.magic = RELAY_FLASH_MAGIC;
	image.version = RELAY_FLASH_VERSION;
	memcpy(&image.state, &relay_state, sizeof(relay_state));
	image.checksum = relay_storage_checksum((const uint8_t *)&image.state,
			sizeof(image.state));

	memset(buffer, 0xFF, sizeof(buffer));
	memcpy(buffer, &image, sizeof(image));
	total = (sizeof(image) + 3U) & ~3U;

	HAL_FLASH_Unlock();

	erase.TypeErase = FLASH_TYPEERASE_SECTORS;
	erase.Sector = RELAY_FLASH_SECTOR;
	erase.NbSectors = 1;
	erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;

	status = HAL_FLASHEx_Erase(&erase, &error);
	if (status != HAL_OK)
	{
		HAL_FLASH_Lock();
		return 0;
	}

	for (uint32_t i = 0; i < total; i += 4)
	{
		uint32_t word;

		memcpy(&word, &buffer[i], 4);
		status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,
				RELAY_FLASH_ADDR + i, word);
		if (status != HAL_OK)
		{
			HAL_FLASH_Lock();
			return 0;
		}
	}

	HAL_FLASH_Lock();
	return 1;
}

static uint8_t relay_storage_load(void)
{
	relay_storage_image_t image;

	memcpy(&image, (const void *)RELAY_FLASH_ADDR, sizeof(image));

	if (image.magic != RELAY_FLASH_MAGIC ||
			image.version != RELAY_FLASH_VERSION)
		return 0;

	if (image.checksum != relay_storage_checksum((const uint8_t *)&image.state,
			sizeof(image.state)))
		return 0;

	memcpy(&relay_state, &image.state, sizeof(relay_state));
	return 1;
}

static void relay_restore_state(void)
{
	relay_storage_load();

	for (uint32_t channel = 1; channel <= RELAY_CHANNEL_COUNT; channel++)
		relay_set_level(channel, relay_state.channel_level[channel - 1]);

	for (uint32_t channel = 1; channel <= RELAY_CHANNEL_COUNT; channel++)
		relay_control(channel, relay_state.channel_state[channel - 1]);
}

time_stick sht45_stick ={
    .demgiay1 = 0,
    .demgiay2 = 0,
    .first_read = 1
};
time_stick packed_stick = {
	    .demgiay1 = 0,
	    .demgiay2 = 0,
	    .first_read = 1
};

typedef struct{
	uint8_t error;
}error_tem;
error_tem sht45_tem;
typedef struct{
	int32_t temperature_milli_degC;
	int32_t humidity_milli_RH;
}donvi_mili;
donvi_mili sht45_donvi = {0};
typedef struct{
	uint8_t packet_protocol[256];
	uint8_t packet_big[256];
	uint8_t packet_flag;
}packet;
packet protocol_sensor = {0};
uint8_t size = 0;
uint8_t packet_demo[256];
uint8_t connected = 0;
light_manager_t light_manager = {0};
Light_Event_t light_event;
temperature_manager_t SHT45_previous = {0};
RTC_TimeTypeDef sTime = {0};
RTC_DateTypeDef sDate = {0};
typedef struct{
	uint8_t packed_length;

	float temperature;
	float humidity;
	float BH1750_lux;
}Sensor_data;
Sensor_data data1;
Schedule_t schedule_ss;
uint8_t count;

void Schedule_control(uint8_t* data)
{
	switch (get_schedule_cmt(data, &schedule_ss)) {
		case 1:
			Schedule_Add(&schedule_ss);
            Schedule_SetNextAlarm();
			break;
		case 2:
			Schedule_Delete(schedule_ss.id);
			break;
		case 3:
			Schedule_Update(schedule_ss.id, &schedule_ss);
            Schedule_SetNextAlarm();
			break;
		case 4:
			Schedule_Clear();
			break;
		default:
			break;
	}
}

void message_packet_pub(uint8_t *data, uint32_t length)
{
	uint8_t payload[256] = {0};
	snprintf((char*)payload, sizeof(payload), MESSAGE_FORMAT,
			uid_pack.uid_str, data, HAL_GetTick());
	MQTT_Pub(uid_pack.topic,(char*)payload);
}

void relay_set_level(uint32_t relay_channel, uint8_t level)
{
	uint8_t changed;

	if (relay_channel < 1 || relay_channel > RELAY_CHANNEL_COUNT)
		return;

	changed = relay_state.channel_level[relay_channel - 1] != level;
	relay_state.channel_level[relay_channel - 1] = level;

	if( relay_channel == 5)
	{
	    // Chuyển đổi phần trăm sang giá trị CCR
		uint32_t pulse = ((htim1.Init.Period) * relay_state.channel5_level) / 100;

		__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pulse);
	}
	else if( relay_channel == 6)
	{
		uint32_t pulse = ((htim3.Init.Period) * relay_state.channel6_level) / 100;

		__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);
	}

	if (changed)
		relay_storage_save();
}

void relay_control(uint32_t relay_channel, uint8_t state)
{
	uint8_t changed;

	if (relay_channel < 1 || relay_channel > RELAY_CHANNEL_COUNT)
		return;

	state = state ? 1U : 0U;
	changed = relay_state.channel_state[relay_channel - 1] != state;
	relay_state.channel_state[relay_channel - 1] = state;

	if( 1 <= relay_channel && relay_channel < 5)
	{
		if (state)
		{
			HAL_GPIO_WritePin(GPIOB, RELAY_CHANNEL(relay_channel), GPIO_PIN_SET);
		}
		else
		{
			HAL_GPIO_WritePin(GPIOB, RELAY_CHANNEL(relay_channel), GPIO_PIN_RESET);
		}
	}
	else if( relay_channel == 5)
	{

	    // Chuyển đổi phần trăm sang giá trị CCR
		if(state)
		{
			uint32_t pulse = ((htim1.Init.Period) * relay_state.channel5_level) / 100;

			__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pulse);
			HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
		}
		else
		{
			HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
		}
	}
	else if(relay_channel == 6)
	{
		if(state)
		{
			// Chuyển đổi phần trăm sang giá trị CCR
			uint32_t pulse = ((htim3.Init.Period + 1) * relay_state.channel6_level) / 100;

			__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);
			HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
		}
		else
		{
			HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
		}
	}

	if (changed)
		relay_storage_save();
}

uint8_t relay_get_state(uint32_t relay_channel)
{
	if (relay_channel < 1 || relay_channel > 4)
		return 0;
	return relay_state.channel_state[relay_channel - 1];
}

void STM32_ReadUID(void)
{
    uid_pack.uid[0] = *(uint32_t *)(STM32_UID_BASE);
    uid_pack.uid[1] = *(uint32_t *)(STM32_UID_BASE + 4);
    uid_pack.uid[2] = *(uint32_t *)(STM32_UID_BASE + 8);
    sprintf(uid_pack.uid_str, "%08lX%08lX",
            (unsigned long)uid_pack.uid[1],
            (unsigned long)uid_pack.uid[2]);
    sprintf(uid_pack.topic,DATA_TOPIC, uid_pack.uid_str);
    sprintf(uid_pack.ack_topic,ACK_TOPIC, uid_pack.uid_str);
    sprintf(uid_pack.cmd_topic, CMD_TOPIC, uid_pack.uid_str);
}

ESP_status temper_event_pub(float temper_data)
{
	temp_manager.even_pending = Temperature_CheckEvent(temper_data);
	if(temp_manager.even_pending != temper_none_event &&
			HAL_GetTick() - temp_manager.last_event_send >= EVENT_COOLDOWN)
	{
        temp_manager.last_event_send = HAL_GetTick();
		switch (temp_manager.even_pending) {
			case temper_good:

				SHT45_previous.previous_temp = get_previous_tempera();
				memset(sensor_string.msg,0,sizeof(sensor_string.msg));
				snprintf(sensor_string.msg,sizeof(sensor_string.msg),
						"%d04%f04%f",temper_good,
						data1.temperature,SHT45_previous.previous_temp);
				return MQTT_Pub(uid_pack.topic,sensor_string.msg);
				break;
			case temper_bad:

				SHT45_previous.previous_temp = get_previous_tempera();
				memset(sensor_string.msg,0,sizeof(sensor_string.msg));
				snprintf(sensor_string.msg,sizeof(sensor_string.msg),
						"%d04%f04%f",temper_good,
						data1.temperature,SHT45_previous.previous_temp);
				return MQTT_Pub(uid_pack.topic,sensor_string.msg);
				break;
			case temper_danger:

				SHT45_previous.previous_temp = get_previous_tempera();
				memset(sensor_string.msg,0,sizeof(sensor_string.msg));
				snprintf(sensor_string.msg,sizeof(sensor_string.msg),
						"%d04%f04%f",temper_good,
						data1.temperature,SHT45_previous.previous_temp);
				return MQTT_Pub(uid_pack.topic,sensor_string.msg);
				break;
			default:
				break;
		}
	}
}

ESP_status light_event_pub(float  lux_data)
{
    light_event = BH1750_ProcessLightEvent(data1.BH1750_lux);
    if(light_event != LIGHT_EVENT_NONE &&
    		HAL_GetTick() - light_manager.last_send >= EVENT_COOLDOWN)
    {
    	light_manager.last_send = HAL_GetTick();
	    switch (light_event) {
			case LIGHT_EVENT_CHANGE:

				light_manager.previous_lux = get_previous_flux();
				memset(sensor_string.msg,0,sizeof(sensor_string.msg));
	        	snprintf(sensor_string.msg,sizeof(sensor_string.msg),
	        	"2004%f04%f",data1.BH1750_lux,light_manager.previous_lux);
	        	return MQTT_Pub(uid_pack.topic,sensor_string.msg);
				break;
			case LIGHT_EVENT_DARK:

				light_manager.previous_lux = get_previous_flux();
				memset(sensor_string.msg,0,sizeof(sensor_string.msg));
	        	snprintf(sensor_string.msg,sizeof(sensor_string.msg),
	        	"2104%f04%f",data1.BH1750_lux,light_manager.previous_lux);
	        	return MQTT_Pub(uid_pack.topic,sensor_string.msg);
				break;
			case LIGHT_STATE_BRIGHT:

				light_manager.previous_lux = get_previous_flux();
				memset(sensor_string.msg,0,sizeof(sensor_string.msg));
	        	snprintf(sensor_string.msg,sizeof(sensor_string.msg),
	        	"2204%f04%f",data1.BH1750_lux,light_manager.previous_lux);
	        	return MQTT_Pub(uid_pack.topic,sensor_string.msg);
				break;
			default:
				break;
		}

    }
}

void relay_event_data(uint8_t *data)
{
	uint8_t* ptr = data;
	for(uint8_t channel = 1; channel <= RELAY_CHANNEL_COUNT; channel++)
	{
		uint8_t state = relay_state.channel_state[channel - 1];
		sprintf((char*)ptr, RELAY_MESSAGE(channel, state));
		ptr += strlen((char*)ptr);
		if(channel < RELAY_CHANNEL_COUNT)
		{
			sprintf((char*)ptr, ", ");
			ptr += strlen((char*)ptr);
		}
	}
}

void relay_event_pub(void)
{
	uint8_t payload[150] = {0};
	relay_event_data(payload);
	message_packet_pub(payload, strlen((char*)payload));
}

void ack_pub(uint32_t cid, const char *status)
{
    char ack_payload[96] = {0};
    snprintf(ack_payload, sizeof(ack_payload),
             "{\"uid\":\"%s\",\"cid\":%lu,\"status\":\"%s\"}",
             uid_pack.uid_str, (unsigned long)cid, status);
    MQTT_Pub(uid_pack.ack_topic, ack_payload);
}
void LED_SetBrightness(uint8_t brightness)
{
    // Giới hạn độ sáng từ 0 đến 100

}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */


  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_TIM1_Init();
  MX_USART2_UART_Init();
  MX_TIM3_Init();
  MX_I2C1_Init();
  MX_ADC1_Init();
  MX_RTC_Init();
  MX_USART6_UART_Init();
  /* USER CODE BEGIN 2 */

LD2410_Init(&huart6);
sht4x_init(SHT45_I2C_ADDR_44);
sht4x_soft_reset();
sensirion_i2c_hal_sleep_usec(10000);

BH1750_Init(&hi2c1);
BH1750_SetMode(CONTINUOUS_HIGH_RES_MODE_2);
if(CCS811_Init(&hi2c1))
	_log("init ccs811 fail");
HAL_TIM_Base_Start(&htim3);
HAL_TIM_Base_Start(&htim1);
relay_restore_state();


RTC_read_time();

void Servo_SetAngle(uint8_t angle)
{
    if (angle > 180)
    {
        angle = 180;
    }

    uint16_t pulse = 1000 + (angle * 1000) / 180;

    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pulse);
}


STM32_ReadUID();
ESP8266_init();
connected = (ESP8266connect_Wifi(buffer, sizeof(buffer), uid_pack.uid_str, "Quoc", "01676634901") == 0);
RTC_Update_From_NTP();
MQTT_Sub(uid_pack.cmd_topic);
MQTT_Sub(uid_pack.ack_topic);
Schedule_Init(&schedule_ss);
Threshold_Init();
Schedule_SetNextAlarm();
Threshold_SubscribeAll();
if (connected)
	relay_event_pub();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
//	    LED_SetBrightness(0);    // Tắt LED
//	    HAL_Delay(2000);

//	    LED_SetBrightness(10);   // Sáng 25%
//	    HAL_Delay(2000);

//	    LED_SetBrightness(50);   // Sáng 50%
//	    HAL_Delay(2000);
//
//	    LED_SetBrightness(75);   // Sáng 75%
//	    HAL_Delay(2000);
//
//	    LED_SetBrightness(100);  // Sáng tối đa
//	    HAL_Delay(2000);
	  if(connected == 0)
	  {
		  connected = (ESP8266connect_Wifi(buffer, sizeof(buffer), uid_pack.uid_str, "Quoc", "01676634901") == 0);
		  RTC_Update_From_NTP();
		  MQTT_Sub(uid_pack.cmd_topic);
		  MQTT_Sub(uid_pack.ack_topic);
		  if (connected)
			  relay_event_pub();
	  }

	  if(sht45_stick.first_read||HAL_GetTick()- sht45_stick.demgiay1 > PERIODIC_GETDATA_TIME)
	  {
		  sht45_stick.first_read = 0;
		  sht45_stick.demgiay1 = HAL_GetTick();
		    sht45_tem.error = sht4x_measure_high_precision(&sht45_donvi.temperature_milli_degC, &sht45_donvi.humidity_milli_RH);

		    if (sht45_tem.error == NO_ERROR)
		    {
		        data1.temperature = sht45_donvi.temperature_milli_degC / 1000.0f;

		        data1.humidity = sht45_donvi.humidity_milli_RH / 1000.0f;

		        // Xu ly du lieu tai day
		    }
		    else
		    {
		    	_log("hello from stm32\r\n");
		        // Loi giao tiep I2C
		    }

		    BH1750_ReadLight(&data1.BH1750_lux);
	  }
	    // GỬI DỮ LIỆU KHI CÓ SỰ KIỆN
	  if(HAL_GetTick()-packed_stick.demgiay2 > 4000)
	  {
		  packed_stick.demgiay2 = HAL_GetTick();
		    temper_event_pub(data1.temperature);
		    light_event_pub(data1.BH1750_lux);
	  }

    	if(packed_stick.first_read||(HAL_GetTick() - packed_stick.demgiay1) > PERIODIC_SEND_TIME)
    	{
    		packed_stick.first_read = 0;
    		packed_stick.demgiay1 = HAL_GetTick();
    		CCS811_Data ccs_data = {0};
    		CCS811_ReadData(&ccs_data);
/*    		sht45_donvi.temperature_milli_degC = 32.02;
    		sht45_donvi.humidity_milli_RH = 67.06;
    		data1.BH1750_lux = 45.12;*/
	        snprintf(sensor_string.msg, sizeof(sensor_string.msg),
	        		"{\"temp\": %0.2f, \"humi\": %0.2f, \"light\": %0.2f, \"co2\": %d, \"tvoc\": %d}",
	        		data1.temperature,data1.humidity,data1.BH1750_lux, ccs_data.eco2, ccs_data.tvoc);
	        _log(sensor_string.msg);
    		MQTT_Pub(uid_pack.topic,sensor_string.msg);
//    		if(protocol_sensor.packet_flag == 0)
//    		{
//        		packet_temper(&data1.temperature, protocol_sensor.packet_big, &size);
//        		packet_humidity(&data1.humidity, protocol_sensor.packet_big, &size);
//        		packet_lux(&data1.BH1750_lux, protocol_sensor.packet_big, &size);
//        		protocol_sensor.packet_flag = endcode(protocol_sensor.packet_protocol,
//        		sizeof(protocol_sensor.packet_protocol), protocol_sensor.packet_big, size);
//    		}
//	        snprintf(sensor_string.msg, sizeof(sensor_string.msg),"%s", protocol_sensor.packet_protocol);
//	   		MQTT_Pub(uid_pack.topic, protocol_sensor.packet_protocol);
////	   		sht45_donvi.temperature_milli_degC = 0;
////	   		sht45_donvi.humidity_milli_RH = 0;
////	   		data1.BH1750_lux = 0;
////    		decode_large(protocol_sensor.packet_protocol, packet_demo, &data1.temperature,
////    				&data1.humidity, &data1.BH1750_lux, &data1.packed_length);
////    		MQTT_Pub("demo_f401_7392/home/sensor",packet_protocol);
    	}
    	uint8_t data[256] = {0};
    	if (Get_uart_subbuff(data, sizeof(data)) != NULL)
    	{
    		char topic[96] = {0};
    		char payload[256] = {0};

    		if(strstr(data,"+MQTTDISCONNECTED") != NULL)
    		{
    			connected = 0;
    		}

    		if (ESP8266_ParseSubMessage((const char *)data,
    				topic, sizeof(topic), payload, sizeof(payload)))
    		{
    			if (Threshold_IsSourceTopic(topic))
    			{
    				Threshold_HandleTelemetry(topic, payload);
    			}
    			else if (strcmp(topic, uid_pack.cmd_topic) == 0 )
    			{
    				uint32_t cid = 0;
    				int ret = MQTT_ParseCommand(payload, &cid);   
   					ack_pub(cid, ret == 0 ? "success" : "error");
    			}
    		}
    		else if (strcmp(topic, uid_pack.cmd_topic) == 0 )
    		{
    			uint32_t cid = 0;
    			int ret = MQTT_ParseCommand((const char *)data, &cid);
    			ack_pub(cid, ret == 0 ? "success" : "error");
    		}
    	}

    	if(schedule_manager.schedule_flag)
        {
        	schedule_manager.schedule_flag = 0;
        	HAL_RTC_DeactivateAlarm(&hrtc, RTC_ALARM_A);
            // Tìm lịch theo schedule_due_id
            for(uint8_t i = 0; i < schedule_manager.schedule_count; i++)
            {
                if(schedule_manager.schedule_list[i].id == schedule_manager.schdule_due_id)
                {
                    // Thực hiện điều khiển thiết bị
					relay_control(schedule_manager.schedule_list[i].device_id, schedule_manager.schedule_list[i].action);
					relay_event_pub();
                    break;
                }
            }
            Schedule_SetNextAlarm();
        }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE|RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSE;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
