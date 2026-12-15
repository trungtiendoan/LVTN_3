#if !defined(__COMMAND_H)
#define __COMMAND_H

#include <stdint.h>
#include <stddef.h>

/* Parse one MQTT command JSON frame into the global mqtt_command struct. */
void MQTT_ParseCommand(const char *json);

#endif /* __COMMAND_H */
