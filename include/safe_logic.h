#ifndef SAFE_LOGIC_H
#define SAFE_LOGIC_H
#include <stdint.h>
#include "safe_config.h"

typedef enum {
    SAFE_STANDBY, SAFE_ENTRY, SAFE_UNLOCKED, SAFE_ALARM,
    SAFE_COOLDOWN, SAFE_REARM
} SafeState;

typedef struct {
    SafeState state;
    uint32_t state_since;
    char entered[PIN_LENGTH];
    unsigned int length, failures, close_count, away_count;
    unsigned int overflow, wrong_pin;
} Safe;

void safe_init(Safe *safe, uint32_t now);
void safe_step(Safe *safe, uint32_t now, char key,
               int new_distance, int valid_distance, unsigned int distance_cm);
int safe_unlocked(const Safe *safe);
int safe_alarm_on(const Safe *safe);
#endif
