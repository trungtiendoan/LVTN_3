/*
 * ESP8266.c
 *
 *  Created on: Sep 27, 2026
 *      Author: hello
 */
#include "ESP8266.h"
#include "usart.h"
#include "schedule.h"
#include "main.h"
ESP_status ESP8266_WaitACK(char* out,
		uint16_t length, char* ack, uint32_t timeout)
{
	char temp[256] = {0};

	char* buff = (out!= NULL) ? out : temp;
	if(length == 0)
		length = 256;

	int stick = HAL_GetTick();
	while(HAL_GetTick()-stick < timeout)
	{
		_wait_usart(1000);
		Get_uart_buff(buff, length - strlen(buff));
		out[length] = 0;
		if(strstr(buff, ack))
		{
			return ESP_OK;
		}
		else if( strstr(buff, "ERROR"))
		{

			return ESP_error;
		}

	}
	out[0] = 0;
	return ESP_Not_feedback;
}

ESP_status  ESP8266_SendCommand(char * data,
		char* ack, char* out, uint16_t length, uint32_t timeout)
{

	HAL_UART_Transmit(&huart1, (uint8_t *)data, strlen(data), 1000);

	return ESP8266_WaitACK(out, length , ack , timeout);
}

ESP_status ESP8266_init(void)
{
	char rxbufflog[256] ={0};
	ESP_status res;
	HAL_Delay(1000);
//	res = ESP8266_SendCommand("AT+RESTORE\r\n", "OK", rxbufflog, sizeof(rxbufflog), 15000);
//	_log(rxbufflog);
//	HAL_Delay(5000);

	res = ESP8266_SendCommand("AT\r\n", "OK", rxbufflog, 256, 15000);
	_log(rxbufflog);
	if(res != ESP_OK)
	{
		_log("ESP not responding\r\n");
		return res;
	}
	memset(rxbufflog, 0 , 256);
	res = ESP8266_SendCommand("ATE0\r\n", "OK", rxbufflog, sizeof(rxbufflog), 2000);
	_log(rxbufflog);
	if(res != ESP_OK)
	{
		return res;
	}
	memset(rxbufflog, 0 , 256);
	res = ESP8266_SendCommand("AT+GMR\r\n", "OK", rxbufflog, sizeof(rxbufflog), 2000);
	_log(rxbufflog);
	if(res != ESP_OK)
	{
		return res;
	}
	return res;
}
ESP_status ESP_GetIp(char* ip_buffer, uint32_t bufflen)
{
	ESP_status res;
	return res;
}
ESP_status ESP8266connect_Wifi(char *ip_buffer, uint32_t bufflen, char* cliId, char* ssid, char*password)
{
	char* Client_id = "quoc";
	char* host = "broker.emqx.io";
	char* port = "1883";
	ESP_status res;
	char CWJAP_buffer[128]= {0};
	char Print_buffer[256] = {0};
	char log[512] = {0};
	res = ESP8266_SendCommand("AT+CWMODE?\r\n", "OK", log, 512, 2000);
	if(strstr(log,"+CWMODE:1") != NULL)
	{
		_log(log);
		_log("WiFi mode Station");
	}
	else if(strstr(log,"ERROR") != NULL)
	{
		_log("TOI DAU HANG, GIUONG CO TRANG");
	}
	else if(log,"+CWMODE:" != NULL)
	{
		res = ESP8266_SendCommand("AT+CWMODE=1\r\n", "OK", log, 512, 2000);
		if(res == ESP_OK)
		{
			_log(" WiFi mode Station");
		}
	}
	snprintf(Print_buffer,sizeof(Print_buffer),"Dang ket noi voi WiFi ten la: %s",ssid);
	_log(Print_buffer);
	snprintf(CWJAP_buffer,sizeof(CWJAP_buffer),"AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, password);

	res = res = ESP8266_SendCommand("AT+CWSTATE?\r\n", "OK", log, 512, 10000);

	if(strstr(log,"+CWSTATE:2") != NULL)
	{
		_log(log);
		_log("Da ket noi WiFi");
	}
	else if(strstr(log,"ERROR") != NULL)
	{
		_log("TOI DAU HANG, GIUONG CO TRANG");
	}
	else
	{
		res = ESP8266_SendCommand(CWJAP_buffer, "OK", log, 512, 10000);
		_log(log);
	}

	res = ESP8266_SendCommand("AT+MQTTCLEAN=0", "OK", log, 512, 15000);
	if(res == ESP_OK)
	{
		_log("clean_ok");
	}
	if(res == ESP_error)
	{
		_log("clean_error ");
	}

	snprintf(Print_buffer,sizeof(Print_buffer),"Dang tao client_id la:cli %s", cliId);
	_log(Print_buffer);

	char MQTT_USER_CFG[256] = {0};
	snprintf(MQTT_USER_CFG,sizeof(MQTT_USER_CFG),"AT+MQTTUSERCFG=0,1,\"cli%s\",\"\",\"\",0,0,\"\"\r\n",cliId);

	_log(MQTT_USER_CFG);

	res = ESP8266_SendCommand(MQTT_USER_CFG, "OK", log, 512, 15000);
	_log(log);
	if(res == ESP_OK)
	{
		_log("Da tao client ten la ESP01_7400 ");
	}
	if(res == ESP_error)
	{
		_log("khong tao duoc client esp ");
	}
	res = ESP8266_SendCommand(MQTT_USER_CFG, "OK", log, 512, 15000);
	_log(log);
	memset(Print_buffer,0,sizeof(Print_buffer));
	snprintf(Print_buffer,sizeof(Print_buffer),"Dang ket noi toi host la: %s",host);
	_log(Print_buffer);
	char MQTT_CONN[256] = {0};
	snprintf(MQTT_CONN,sizeof(MQTT_CONN),"AT+MQTTCONN=0,\"%s\",%s,0\r\n",host,port);
	memset(log,0,512);
	res = ESP8266_SendCommand("AT+MQTTCONN?\r\n", "OK", log, 512, 15000);
	_log(log);
	if(strstr(log,"+MQTTCONN:2") != NULL)
	{
		_log(log);
	}
	else if(strstr(log,"ERROR") != NULL)
	{
		_log("TOI DAU HANG, GIUONG CO TRANG");
	}
	else
	{
		_log("mqtt new cli");
		memset(log,0,512);
		res = ESP8266_SendCommand(MQTT_CONN, "OK", log, 512, 15000);
		_log(log);
	}
	return res;
}
ESP_status MQTT_Sub(char * subcribe)
{
	ESP_status res;
	_log("Dang tien hanh subcribe");
	char MQTT_SUB[256] = {0};
	char log[512] = {0};
	memset(log,0,512);
	res = ESP8266_SendCommand("AT+MQTTSUB?\r\n", "OK", log, 512, 1000);

	if(strstr(log, subcribe))
	{
		_log(log);
	}
	else if(strstr(log,"ERROR"))
	{

	}
	else
	{
		snprintf(MQTT_SUB,sizeof(MQTT_SUB),"AT+MQTTSUB=0,\"%s\",1\r\n",subcribe);
		res = ESP8266_SendCommand(MQTT_SUB, "OK", log, 512, 1000);
		_log(log);
	}
	return res;
}
static void mqtt_escape_payload(const char *in, char *out, size_t out_size)
{
	size_t j = 0;

	if (in == NULL || out == NULL || out_size == 0)
		return;

	for (size_t i = 0; in[i] != '\0' && j + 2 < out_size; i++)
	{
		if (in[i] == '"' || in[i] == '\\')
			out[j++] = '\\';
		out[j++] = in[i];
	}
	out[j] = '\0';
}

/* Tách +MQTTSUBRECV:0,"<topic>",<len>,<payload> thành topic và payload. */
uint8_t ESP8266_ParseSubMessage(const char *raw,
                                char *topic, size_t topic_size,
                                char *payload, size_t payload_size)
{
	const char *p;
	const char *q;
	const char *payload_start;
	size_t len;
	char *end = NULL;
	unsigned long declared_len;

	if (raw == NULL || topic == NULL || payload == NULL ||
	    topic_size == 0 || payload_size == 0)
		return 0;

	p = strstr(raw, "+MQTTSUBRECV:");
	if (p == NULL)
		return 0;

	p = strchr(p, '"');
	if (p == NULL)
		return 0;
	p++;

	q = strchr(p, '"');
	if (q == NULL)
		return 0;

	len = (size_t)(q - p);
	if (len >= topic_size)
		return 0;
	memcpy(topic, p, len);
	topic[len] = '\0';

	p = q + 1;
	while (*p == ',' || *p == ' ')
		p++;

	declared_len = strtoul(p, &end, 10);
	if (end == p || *end != ',')
		return 0;

	p = end + 1;
	payload_start = p;

	len = 0;
	while (payload_start[len] != '\0' &&
	       payload_start[len] != '\r' &&
	       payload_start[len] != '\n')
		len++;

	if (declared_len < len)
		len = (size_t)declared_len;
	if (len >= payload_size)
		return 0;

	memcpy(payload, payload_start, len);
	payload[len] = '\0';

	return 1;
}

ESP_status MQTT_Pub(char * publish_topic, char* publish_string)

{
	ESP_status res;
	_log("Dang tien hanh publish");
	static char MQTT_PUB[1024];
	char Print_buffer[512] = {0};
	char log[512];
	memset(MQTT_PUB, 0, sizeof(MQTT_PUB));
	memset(log,0,512);
	snprintf(MQTT_PUB,sizeof(MQTT_PUB),"AT+MQTTPUBRAW=0,\"%s\",%d,0,0\r\n",publish_topic, strlen(publish_string));
	ESP8266_SendCommand(MQTT_PUB,">", log, 512,10000);
	res =ESP8266_SendCommand(publish_string, "OK", log, 512, 10000);
	_log(log);
	if(res == ESP_OK)
	{
		snprintf(Print_buffer,sizeof(Print_buffer),"Da publish thanh cong voi" \
				" topic la %s voi noi dung la: %s",publish_topic,MQTT_PUB);
		_log(Print_buffer);
	}
	if(res == ESP_error)
	{
		snprintf(Print_buffer,sizeof(Print_buffer),"Da publish thanh cong voi" \
				" topic la %s voi noi dung la: %s",publish_topic,MQTT_PUB);
		_log(Print_buffer);
		_log("That bai khi publish");
		return res;
	}
	return res;
}

uint8_t get_schedule_cmt( uint8_t* search ,Schedule_t *schedule)
{
	uint8_t *ptr_start;
	uint8_t ret;
	int cmt;
	int id;
	int device_id;
	int action;
	int hour;
	int minute;
	int enable;
	int daymask;
	if(strstr(search,"schedule") != NULL)
	{
		ptr_start = strchr(search,'!');

		ret = sscanf(ptr_start+1,"124 01%d 02%d 03%d 04%d 05%d 06%d 07%d 08%02X!",
				   &cmt,
				    &id,
				    &device_id,
				    &action,
				    &hour,
				    &minute,
				    &enable,
				    &daymask);
			if(ret != 8)
			{
				return 127;
			}
		    if(cmt > 255 ||
		       id > 255 ||
		       device_id > 255 ||
		       action > 255 ||
		       hour > 23 ||
		       minute > 59 ||
		       enable > 1 ||
		       daymask > 128)
		    {
		        return 127;
		    }
		    schedule->id = (uint8_t)id;
		    schedule->device_id = (uint8_t)device_id;
		    schedule->action = (uint8_t)action;
		    schedule->hour = (uint8_t)hour;
		    schedule->minute = (uint8_t)minute;
		    schedule->enabled = (uint8_t)enable;
		    schedule->day_mask = (uint8_t)daymask;
		return cmt;
	}
}
