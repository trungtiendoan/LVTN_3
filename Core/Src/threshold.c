#include "threshold.h"
#include "main.h"
#include "ESP8266.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define THRESHOLD_CHANNELS      4
#define THRESHOLD_FLASH_ADDR    0x08040000U
#define THRESHOLD_FLASH_SECTOR  FLASH_SECTOR_6
#define THRESHOLD_MAGIC         0x54485253U

#define SOURCE_TOPIC_FORMAT     "demo_f401_7392/%s/home/sensor"

typedef struct
{
    uint32_t magic;
    uint32_t version;
    uint32_t checksum;
    ThresholdConfig_t cfg[THRESHOLD_CHANNELS];
} ThresholdImage_t;

static ThresholdConfig_t threshold_cfg[THRESHOLD_CHANNELS];

/* ---------- JSON field helpers (independent from command.c) ---------- */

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

static int _parse_string(const char *payload, const char *field, char *data, size_t size)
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

static int _parse_uint8(const char *payload, const char *field, uint8_t *value)
{
    const char *ptr = _find_field(payload, field);
    char *end = NULL;
    unsigned long result;

    if (ptr == NULL || value == NULL || *ptr == '-')
        return -1;

    result = strtoul(ptr, &end, 10);
    if (end == ptr || !_is_json_delimiter(*end))
        return -1;
    if (result > 255UL)
        return -1;

    *value = (uint8_t)result;
    return 0;
}

static int _parse_float_value(const char *payload, const char *field, float *value)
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

/* ---------- Topic helpers ---------- */

static uint8_t _build_source_topic(const char *source_uid, char *topic, size_t size)
{
    if (source_uid == NULL || source_uid[0] == '\0' || topic == NULL || size == 0)
        return 0;

    snprintf(topic, size, SOURCE_TOPIC_FORMAT, source_uid);
    return 1;
}

/* ---------- Flash storage ---------- */

static uint32_t _checksum(const uint8_t *data, uint32_t length)
{
    uint32_t sum = 0;

    for (uint32_t i = 0; i < length; i++)
    {
        sum = (sum << 5) | (sum >> 27);
        sum ^= data[i];
    }

    return sum;
}

static uint8_t _flash_save(void)
{
    ThresholdImage_t image;
    uint8_t buffer[sizeof(ThresholdImage_t) + 4];
    uint32_t total;
    uint32_t error = 0;
    FLASH_EraseInitTypeDef erase;
    HAL_StatusTypeDef status;

    memset(&image, 0xFF, sizeof(image));
    image.magic = THRESHOLD_MAGIC;
    image.version = 1;
    memcpy(image.cfg, threshold_cfg, sizeof(threshold_cfg));
    image.checksum = _checksum((const uint8_t *)image.cfg, sizeof(image.cfg));

    memset(buffer, 0xFF, sizeof(buffer));
    memcpy(buffer, &image, sizeof(image));
    total = (sizeof(image) + 3U) & ~3U;

    HAL_FLASH_Unlock();

    erase.TypeErase = FLASH_TYPEERASE_SECTORS;
    erase.Sector = THRESHOLD_FLASH_SECTOR;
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
                                   THRESHOLD_FLASH_ADDR + i, word);
        if (status != HAL_OK)
        {
            HAL_FLASH_Lock();
            return 0;
        }
    }

    HAL_FLASH_Lock();
    return 1;
}

static uint8_t _flash_load(void)
{
    ThresholdImage_t image;

    memcpy(&image, (const void *)THRESHOLD_FLASH_ADDR, sizeof(image));

    if (image.magic != THRESHOLD_MAGIC || image.version != 1)
        return 0;

    if (image.checksum != _checksum((const uint8_t *)image.cfg, sizeof(image.cfg)))
        return 0;

    memcpy(threshold_cfg, image.cfg, sizeof(threshold_cfg));
    return 1;
}

/* ---------- Public API ---------- */

void Threshold_Init(void)
{
    memset(threshold_cfg, 0, sizeof(threshold_cfg));
    if (!_flash_load())
        memset(threshold_cfg, 0, sizeof(threshold_cfg));
}

void Threshold_SubscribeAll(void)
{
    char topic[96];

    for (uint8_t i = 0; i < THRESHOLD_CHANNELS; i++)
    {
        if (!threshold_cfg[i].enabled)
            continue;

        if (!_build_source_topic(threshold_cfg[i].source_uid, topic, sizeof(topic)))
            continue;

        /* MQTT_Sub bỏ qua nếu topic đã được subscribe. */
        MQTT_Sub(topic);
    }
}

int Threshold_ApplyCommand(const char *payload)
{
    uint8_t channel;
    uint8_t enabled;
    float on_threshold;
    float off_threshold;
    ThresholdConfig_t next;
    ThresholdConfig_t old;
    char topic[96];

    if (payload == NULL)
        return -1;

    if (_parse_uint8(payload, "channel", &channel) != 0 ||
        channel < 1 || channel > THRESHOLD_CHANNELS)
        return -1;

    if (_parse_float_value(payload, "on_threshold", &on_threshold) != 0)
        return -1;

    if (_parse_float_value(payload, "off_threshold", &off_threshold) != 0)
        return -1;

    if (_parse_bool(payload, "enabled", &enabled) != 0)
        return -1;

    old = threshold_cfg[channel - 1];
    next = old;
    next.enabled = enabled;
    next.on_threshold = on_threshold;
    next.off_threshold = off_threshold;

    if (_find_field(payload, "source_uid") != NULL &&
        _parse_string(payload, "source_uid", next.source_uid, sizeof(next.source_uid)) != 0)
        return -1;

    if (_find_field(payload, "source_field") != NULL &&
        _parse_string(payload, "source_field", next.source_field, sizeof(next.source_field)) != 0)
        return -1;

    if (next.enabled &&
        (next.source_uid[0] == '\0' || next.source_field[0] == '\0'))
        return -1;

    threshold_cfg[channel - 1] = next;

    if (!_flash_save())
    {
        threshold_cfg[channel - 1] = old;
        return -1;
    }

    if (next.enabled && _build_source_topic(next.source_uid, topic, sizeof(topic)))
        MQTT_Sub(topic);

    return 0;
}

uint8_t Threshold_IsSourceTopic(const char *topic)
{
    char expected[96];

    if (topic == NULL)
        return 0;

    for (uint8_t i = 0; i < THRESHOLD_CHANNELS; i++)
    {
        if (threshold_cfg[i].source_uid[0] == '\0')
            continue;

        if (_build_source_topic(threshold_cfg[i].source_uid, expected, sizeof(expected)) &&
            strcmp(topic, expected) == 0)
            return 1;
    }

    return 0;
}

void Threshold_HandleTelemetry(const char *topic, const char *payload)
{
    char expected[96];

    if (topic == NULL || payload == NULL)
        return;

    for (uint8_t i = 0; i < THRESHOLD_CHANNELS; i++)
    {
        ThresholdConfig_t *cfg = &threshold_cfg[i];
        float value;
        uint8_t next_state;
        uint8_t current_state;
        uint8_t low_trigger;

        if (!cfg->enabled)
            continue;

        if (!_build_source_topic(cfg->source_uid, expected, sizeof(expected)))
            continue;

        if (strcmp(topic, expected) != 0)
            continue;

        if (_parse_float_value(payload, cfg->source_field, &value) != 0)
            continue;

        low_trigger = (strstr(cfg->source_field, "lux") != NULL ||
                       strstr(cfg->source_field, "light") != NULL);

        current_state = relay_get_state((uint32_t)(i + 1));

        if (low_trigger)
        {
            if (value <= cfg->on_threshold)
                next_state = 1;
            else if (value >= cfg->off_threshold)
                next_state = 0;
            else
                continue;
        }
        else
        {
            if (value >= cfg->on_threshold)
                next_state = 1;
            else if (value <= cfg->off_threshold)
                next_state = 0;
            else
                continue;
        }

        if (next_state != current_state)
        {
            relay_control((uint32_t)(i + 1), next_state);
            relay_event_pub();
        }
    }
}
