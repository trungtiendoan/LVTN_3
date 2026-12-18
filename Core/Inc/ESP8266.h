/*
 * ESP8266.h
 *
 *  Created on: Sep 27, 2026
 *      Author: hello
 */

#ifndef INC_ESP8266_H_
#define INC_ESP8266_H_
#include "main.h"
#include "string.h"
#include "stdio.h"
#include "sensor.h"
#include "stdlib.h"
#include "schedule.h"
#define ESP_uart huart1
#define Log_uart huart2
int _log( char* data );


typedef enum {
	ESP_error = 0,
	ESP_OK,
	ESP_Not_feedback
}ESP_status;
ESP_status ESP8266_init(void);
ESP_status ESP8266connect_Wifi(char *ip_buffer, uint32_t bufflen, char* cliId, char* ssid, char*password);
ESP_status MQTT_Sub(char * subcribe);
ESP_status MQTT_Pub(char * publish_topic, char* publish_string);
uint8_t ESP8266_ParseSubMessage(const char *raw,
                                char *topic, size_t topic_size,
                                char *payload, size_t payload_size);
STATE Subcribe_event_get_data(void);
ESP_status ESP8266_WaitACK(char* out,
		uint16_t length, char* ack, uint32_t timeout);
ESP_status  ESP8266_SendCommand(char * data,
		char* ack, char* out, uint16_t length, uint32_t timeout);
uint8_t get_schedule_cmt( uint8_t* search ,Schedule_t *schedule);
#endif /* INC_ESP8266_H_ */
