#include "command.h"
#include "usart.h"
#include "schedule.h"
#include "main.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Tìm con trỏ tới giá trị JSON của một field dạng "field": value */
static const char *_find_field(const char *payload, const char *field)
{
    char needle[48];
    const char *ptr;

    if (payload == NULL || field == NULL)
        return NULL;

    snprintf(needle, sizeof(needle), "\"%s\"", field);
    ptr = strstr(payload, needle);
    if (ptr == NULL)
        return NULL;

    ptr += strlen(needle);
    while (*ptr == ' ' || *ptr == '\t' || *ptr == '\r' || *ptr == '\n')
        ptr++;

    if (*ptr != ':')
        return NULL;

    ptr++;
    while (*ptr == ' ' || *ptr == '\t' || *ptr == '\r' || *ptr == '\n')
        ptr++;

    return ptr;
}

static int _is_json_delimiter(char c)
{
    return c == ',' || c == '}' || c == ']' || c == ' ' || c == '\t' ||
           c == '\r' || c == '\n' || c == '\0';
}

/* Đọc field dạng chuỗi JSON, ví dụ "command": "set_relay" */
int _parse_field(const char *payload, const char *field, char *data, size_t size)
{
    const char *ptr = _find_field(payload, field);
    size_t len = 0;

    if (ptr == NULL || data == NULL || size == 0 || *ptr != '"')
        return -1;

    ptr++;
    while (*ptr != '\0' && *ptr != '"')
    {
        if (len + 1 >= size)
            return -1;
        data[len++] = *ptr++;
    }

    if (*ptr != '"')
        return -1;

    data[len] = '\0';
    return 0;
}

static int _parse_uint32(const char *payload, const char *field, uint32_t *value)
{
    const char *ptr = _find_field(payload, field);
    char *end = NULL;
    unsigned long result;

    if (ptr == NULL || value == NULL || *ptr == '-')
        return -1;

    result = strtoul(ptr, &end, 10);
    if (end == ptr || !_is_json_delimiter(*end))
        return -1;
    if (result > UINT32_MAX)
        return -1;

    *value = (uint32_t)result;
    return 0;
}

static int _parse_uint8(const char *payload, const char *field, uint8_t *value)
{
    uint32_t temp;

    if (_parse_uint32(payload, field, &temp) != 0 || temp > UINT8_MAX)
        return -1;

    *value = (uint8_t)temp;
    return 0;
}

static int _parse_float(const char *payload, const char *field, float *value)
{
    const char *ptr = _find_field(payload, field);
    char *end = NULL;
    float result;

    if (ptr == NULL || value == NULL)
        return -1;

    result = strtof(ptr, &end);
    if (end == ptr || !_is_json_delimiter(*end))
        return -1;

    *value = result;
    return 0;
}

static int _parse_bool(const char *payload, const char *field, uint8_t *value)
{
    const char *ptr = _find_field(payload, field);

    if (ptr == NULL || value == NULL)
        return -1;

    if (strncmp(ptr, "true", 4) == 0 && _is_json_delimiter(ptr[4]))
    {
        *value = 1;
        return 0;
    }

    if (strncmp(ptr, "false", 5) == 0 && _is_json_delimiter(ptr[5]))
    {
        *value = 0;
        return 0;
    }

    return -1;
}

static int _read_optional_string(const char *payload,
                                 const char *field,
                                 char *data,
                                 size_t size)
{
    if (_find_field(payload, field) == NULL)
        return 0;

    return _parse_field(payload, field, data, size);
}



int set_relay_command(const char *payload)
{
    uint8_t channel;
    uint8_t state;

    if (payload == NULL || channel == NULL || state == NULL)
        return -1;

    if (_parse_uint8(payload, "channel", &channel) != 0)
        return -1;

    if (_parse_bool(payload, "state", &state) != 0)
        return -1;

    relay_control(channel, state);

    return 0;
}

char Dayofweek(char* dateofweek, uint8_t* mark)
{
	if(strstr(dateofweek,"Mon") != NULL)
	{
		*mark |= 0x01;
		return 1;
	}
	else if(strstr(dateofweek,"Tue") != NULL)
	{
		*mark |= 0x02;
		return 2;
	}
	else if(strstr(dateofweek,"Wed") != NULL)
	{
		*mark |= 0x04;
		return 3;
	}
	else if(strstr(dateofweek,"Thu") != NULL)
	{
		*mark |= 0x08;
		return 4;
	}
	else if(strstr(dateofweek,"Fri") != NULL)
	{
		*mark |= 0x10;
		return 5;
	}
	else if(strstr(dateofweek,"Sat") != NULL)
	{
		*mark |= 0x20;
		return 6;
	}
	else if(strstr(dateofweek,"Sun") != NULL)
	{
		*mark |= 0x40;
		return 7;
	}
	else
	{
		 return 127;
	}
}

char timeofday(char* timeofday, uint8_t* hour, uint8_t* minute)
{
    sscanf(timeofday, "%*[^-]-%hhu:%hhu", hour, minute);
    if (*hour > 23 || *minute > 59)
        return 127;
}
char actionofschedule(char* action, uint8_t* action_value)
{
    if(strstr(action,"On") != NULL)
    {
        *action_value = ACTION_ON;
        return 1;
    }
    else if(strstr(action,"Off") != NULL)
    {
        *action_value = ACTION_OFF;
        return 0;
    }
    else
    {
         return 127;
    }
}

uint8_t get_schedule_cmt( char* payload )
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

    Schedule_t schedule = {0};
    
    _parse_uint8(payload, "channel", &schedule.device_id);
    Schedule_ClearbyDeviceId(schedule.device_id);

    for (uint8_t i = 0; i < 8; i++)
    {
        char key[8];
        char entry[20] = {0};

        snprintf(key, sizeof(key), "sch%u", (unsigned)(i + 1));

        if (_find_field(payload, key) == NULL)
            continue;

        if (_parse_field(payload, key, entry, sizeof(entry)) != 0 ||
            entry[0] == '\0')
            return -1;


        ret = Dayofweek(entry, &schedule.day_mask);
        if (ret == 127)
            return -1;
        ret = timeofday(entry, &schedule.hour, &schedule.minute);
        if (ret == 127)
            return -1;
        ret = actionofschedule(entry, &schedule.action);
        if (ret == 127)
            return -1;

        schedule.enabled = 1;
        Schedule_Add(&schedule);

    }

    return cmt;
	
}

int _set_threshold_command(const char *payload)
{
    uint8_t channel;
    _parse_uint8(payload, "channel", &channel);

    if (payload == NULL || channel < 1 || channel > 4)
        return -1;

    if (_parse_float(payload, "on_threshold", &mqtt_command[channel].on_threshold) != 0)
        return -1;
    if (_parse_float(payload, "off_threshold", &mqtt_command[channel].off_threshold) != 0)
        return -1;
    if (_parse_bool(payload, "enabled", &mqtt_command[channel].enabled) != 0)
        return -1;
    if (_read_optional_string(payload, "source_uid",
                              mqtt_command[channel].source_uid,
                              sizeof(mqtt_command[channel].source_uid)) != 0)
        return -1;
    if (_read_optional_string(payload, "source_field",
                              mqtt_command[channel].source_field,
                              sizeof(mqtt_command[channel].source_field)) != 0)
        return -1;

    return 0;
}

int command_handler(const char *payload)
{
    char command[20] = {0};

    if (payload == NULL)
        return -1;

    if (_parse_field(payload, "command", command, sizeof(command)) != 0)
        return -1;

    if (strcmp(command, "set_relay") == 0)
    {
        return set_relay_command(payload);
    }
    else if (strcmp(command, "set_level") == 0)
    {
        return _parse_uint8(payload, "level", &mqtt_command[channel].level);
    }
    else if (strcmp(command, "set_threshold") == 0)
    {
       return _set_threshold_command(payload);
    }
    else if (strcmp(command, "set_schedule") == 0)
    {
       return _set_schedule_command(payload);
    }
    else if (strcmp(command, "get_schedule") == 0)
    {
        /* Chỉ cần channel, đã đọc ở trên. */
    }
    else
    {
        return -1;
    }
    
    return 0;
}


int MQTT_ParseCommand(const char *json, uint32_t* cid)
{
    int ret;
    memset(&mqtt_command, 0, sizeof(mqtt_command));
    ret = command_handler(json);
    *cid = mqtt_command.cid;
    return ret;
}
