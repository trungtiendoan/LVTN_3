#ifndef INC_THRESHOLD_H_
#define INC_THRESHOLD_H_

#include <stdint.h>

typedef struct
{
    uint8_t enabled;
    uint8_t reserved[3];
    float on_threshold;
    float off_threshold;
    char source_uid[24];
    char source_field[32];
} ThresholdConfig_t;

void Threshold_Init(void);
void Threshold_SubscribeAll(void);
int Threshold_ApplyCommand(const char *payload);
uint8_t Threshold_IsSourceTopic(const char *topic);
void Threshold_HandleTelemetry(const char *topic, const char *payload);

/* Relay helpers implemented in main.c */
void relay_control(uint32_t relay_channel, uint8_t state);
uint8_t relay_get_state(uint32_t relay_channel);
void relay_event_pub(void);

#endif /* INC_THRESHOLD_H_ */
