#if !defined(__COMMAND_H)
#define __COMMAND_H

#include <stdint.h>
#include <stddef.h>

int MQTT_ParseCommand(const char *json, uint32_t *cid);
int _parse_field(const char *payload, const char *field, char *data, size_t size);
int set_relay_command(const char *payload);
int set_level_command(const char *payload);
int command_handler(const char *payload);

#endif /* __COMMAND_H */
