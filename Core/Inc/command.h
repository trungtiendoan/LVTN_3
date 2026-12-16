#if !defined(__COMMAND_H)
#define __COMMAND_H

#include <stdint.h>
#include <stddef.h>

/* Parse one MQTT command JSON frame into the global mqtt_command struct. */
void MQTT_ParseCommand(const char *json);

/* Lower-level helpers used by command.c. */
int _parse_field(const char *payload, const char *field, char *data, size_t size);
int set_relay_command(const char *payload, uint8_t *channel, uint8_t *state);
int command_handler(const char *payload);

#endif /* __COMMAND_H */
