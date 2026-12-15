#include "command.h"
#include "usart.h"
#include "jsmn.h"

#include <limits.h>
#include <string.h>

/* Trả về token tiếp theo sau toàn bộ subtree */
static int JSON_NextToken(jsmntok_t *tokens, int count, int index)
{
    int i = index + 1;

    while (i < count && tokens[i].start < tokens[index].end)
    {
        i++;
    }

    return i;
}

/* So sánh nội dung string token với key */
static uint8_t JSON_TokenEqual(const char *json, jsmntok_t *token, const char *str)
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
    if (object_index < 0 || object_index >= count ||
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

    size_t len = (size_t)(token->end - token->start);

    if (len >= dest_size)
        return 0;

    memcpy(dest, json + token->start, len);
    dest[len] = '\0';

    return 1;
}

/* Đọc số nguyên không dấu */
static uint8_t JSON_ReadUInt(const char *json, jsmntok_t *token, uint32_t *value)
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

        uint32_t digit = (uint32_t)(c - '0');

        if (result > (UINT32_MAX - digit) / 10U)
            return 0;

        result = result * 10U + digit;
    }

    *value = result;
    return 1;
}

/* Đọc số thực không dấu (dạng 28 hoặc 28.5) */
static uint8_t JSON_ReadFloat(const char *json, jsmntok_t *token, float *value)
{
    if (token->type != JSMN_PRIMITIVE || token->start >= token->end)
        return 0;

    double result = 0.0;
    double divisor = 1.0;
    uint8_t after_dot = 0;
    uint8_t seen_digit = 0;

    for (int i = token->start; i < token->end; i++)
    {
        char c = json[i];

        if (c >= '0' && c <= '9')
        {
            seen_digit = 1;
            result = result * 10.0 + (double)(c - '0');
            if (after_dot)
                divisor *= 10.0;
        }
        else if (c == '.' && !after_dot)
        {
            after_dot = 1;
        }
        else
        {
            return 0;
        }
    }

    if (!seen_digit)
        return 0;

    *value = (float)(result / divisor);
    return 1;
}

/* Đọc boolean token: 1 = true, 0 = false, -1 = không hợp lệ */
static int8_t JSON_ReadBool(const char *json, jsmntok_t *token)
{
    int len;

    if (token->type != JSMN_PRIMITIVE)
        return -1;

    len = token->end - token->start;

    if (len == 4 && memcmp(json + token->start, "true", 4) == 0)
        return 1;
    if (len == 5 && memcmp(json + token->start, "false", 5) == 0)
        return 0;

    return -1;
}

static uint8_t JSON_ReadU8(const char *json, jsmntok_t *token, uint8_t *value)
{
    uint32_t temp;

    if (!JSON_ReadUInt(json, token, &temp) || temp > UINT8_MAX)
        return 0;

    *value = (uint8_t)temp;
    return 1;
}

static uint8_t JSON_CopyOptionalString(const char *json,
                                       jsmntok_t *tokens,
                                       int count,
                                       int object_index,
                                       const char *key,
                                       char *dest,
                                       size_t dest_size)
{
    int index = JSON_FindKey(json, tokens, count, object_index, key);

    if (index < 0)
        return 1;
    return JSON_CopyString(json, &tokens[index], dest, dest_size);
}

void MQTT_ParseCommand(const char *json)
{
    jsmn_parser parser;
    jsmntok_t tokens[40];

    const char *json_start;
    int count;
    int command_id_idx;
    int cid_idx;
    int command_idx;
    int parameters_idx;
    int channel_idx;

    uint32_t cid_temp;

    memset(&mqtt_command, 0, sizeof(mqtt_command));

    if (json == NULL)
        return;

    json_start = strchr(json, '{');
    if (json_start == NULL)
        return;

    jsmn_init(&parser);
    count = jsmn_parse(&parser, json_start, strlen(json_start), tokens,
                       (int)(sizeof(tokens) / sizeof(tokens[0])));

    if (count <= 0 || tokens[0].type != JSMN_OBJECT)
        return;

    command_id_idx = JSON_FindKey(json_start, tokens, count, 0, "command_id");
    cid_idx = JSON_FindKey(json_start, tokens, count, 0, "cid");
    command_idx = JSON_FindKey(json_start, tokens, count, 0, "command");
    parameters_idx = JSON_FindKey(json_start, tokens, count, 0, "parameters");

    if (command_id_idx < 0 || cid_idx < 0 ||
        command_idx < 0 || parameters_idx < 0)
        return;

    if (tokens[parameters_idx].type != JSMN_OBJECT)
        return;

    if (!JSON_CopyString(json_start, &tokens[command_id_idx],
                         mqtt_command.command_id, sizeof(mqtt_command.command_id)))
        return;

    if (!JSON_CopyString(json_start, &tokens[command_idx],
                         mqtt_command.command, sizeof(mqtt_command.command)))
        return;

    if (!JSON_ReadUInt(json_start, &tokens[cid_idx], &cid_temp))
        return;

    channel_idx = JSON_FindKey(json_start, tokens, count, parameters_idx, "channel");
    if (channel_idx < 0)
        return;

    if (!JSON_ReadU8(json_start, &tokens[channel_idx], &mqtt_command.channel))
        return;

    if (strcmp(mqtt_command.command, "set_relay") == 0)
    {
        int state_idx = JSON_FindKey(json_start, tokens, count, parameters_idx, "state");
        int8_t state;

        if (state_idx < 0)
            return;

        state = JSON_ReadBool(json_start, &tokens[state_idx]);
        if (state < 0)
            return;

        mqtt_command.state = (uint8_t)state;
    }
    else if (strcmp(mqtt_command.command, "set_level") == 0)
    {
        int level_idx = JSON_FindKey(json_start, tokens, count, parameters_idx, "level");

        if (level_idx < 0 ||
            !JSON_ReadU8(json_start, &tokens[level_idx], &mqtt_command.level))
            return;
    }
    else if (strcmp(mqtt_command.command, "set_threshold") == 0)
    {
        int on_idx = JSON_FindKey(json_start, tokens, count, parameters_idx, "on_threshold");
        int off_idx = JSON_FindKey(json_start, tokens, count, parameters_idx, "off_threshold");
        int enabled_idx = JSON_FindKey(json_start, tokens, count, parameters_idx, "enabled");
        int8_t enabled;

        if (on_idx < 0 || off_idx < 0 || enabled_idx < 0)
            return;

        if (!JSON_ReadFloat(json_start, &tokens[on_idx], &mqtt_command.on_threshold))
            return;

        if (!JSON_ReadFloat(json_start, &tokens[off_idx], &mqtt_command.off_threshold))
            return;

        enabled = JSON_ReadBool(json_start, &tokens[enabled_idx]);
        if (enabled < 0)
            return;

        mqtt_command.enabled = (uint8_t)enabled;

        if (!JSON_CopyOptionalString(json_start, tokens, count, parameters_idx,
                                     "source_uid", mqtt_command.source_uid,
                                     sizeof(mqtt_command.source_uid)))
            return;

        if (!JSON_CopyOptionalString(json_start, tokens, count, parameters_idx,
                                     "source_field", mqtt_command.source_field,
                                     sizeof(mqtt_command.source_field)))
            return;
    }
    else if (strcmp(mqtt_command.command, "set_schedule") == 0)
    {
        for (uint8_t i = 0; i < 8; i++)
        {
            char key[8];

            key[0] = 's';
            key[1] = 'c';
            key[2] = 'h';
            key[3] = (char)('1' + i);
            key[4] = '\0';

            int entry_idx = JSON_FindKey(json_start, tokens, count, parameters_idx, key);
            if (entry_idx < 0)
                continue;

            if (!JSON_CopyString(json_start, &tokens[entry_idx],
                                 mqtt_command.schedule[mqtt_command.schedule_count],
                                 sizeof(mqtt_command.schedule[0])))
                return;

            mqtt_command.schedule_count++;
        }
    }
    else if (strcmp(mqtt_command.command, "get_schedule") == 0)
    {
        /* Chỉ cần channel, đã đọc ở trên. */
    }
    else
    {
        return;
    }

    mqtt_command.cid = cid_temp;
    mqtt_command.valid = 1;
}
