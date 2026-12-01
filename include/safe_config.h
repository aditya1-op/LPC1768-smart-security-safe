#ifndef SAFE_CONFIG_H
#define SAFE_CONFIG_H

/* Demonstration PIN only. Change before sharing a physical prototype. */
#define SAFE_PIN                 "1234"
#define PIN_LENGTH               4
#define PRESENCE_CM              20
#define REARM_CM                 25
#define ENTRY_TIMEOUT_MS         15000
#define UNLOCK_TIME_MS           5000
#define ALARM_TIME_MS            10000
#define COOLDOWN_TIME_MS         20000
#define MAX_FAILURES             3
#define SERVO_LOCK_US            1000
#define SERVO_UNLOCK_US          1500
#define SERVO_PERIOD_US          20000
#define SONAR_INTERVAL_MS        70
#define SONAR_TIMEOUT_US         30000
#define KEY_DEBOUNCE_MS          25

#endif
