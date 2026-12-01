#include "safe_logic.h"

typedef char PinLengthMustMatch[(sizeof(SAFE_PIN) == PIN_LENGTH + 1) ? 1 : -1];

static void clear_pin(Safe *s)
{
    unsigned int i;
    for (i = 0; i < PIN_LENGTH; i++) s->entered[i] = 0;
    s->length = 0;
    s->overflow = 0;
    s->wrong_pin = 0;
}

static void enter_state(Safe *s, SafeState state, uint32_t now)
{
    s->state = state;
    s->state_since = now;
    s->close_count = 0;
    s->away_count = 0;
    clear_pin(s);
}

void safe_init(Safe *s, uint32_t now)
{
    s->failures = 0;
    enter_state(s, SAFE_STANDBY, now);
}

static int pin_matches(const Safe *s)
{
    static const char expected[] = SAFE_PIN;
    unsigned int i, different = 0;
    if (s->length != PIN_LENGTH || s->overflow) return 0;
    for (i = 0; i < PIN_LENGTH; i++)
        different |= (unsigned char)s->entered[i] ^ (unsigned char)expected[i];
    return different == 0;
}

void safe_step(Safe *s, uint32_t now, char key,
               int new_distance, int valid_distance, unsigned int distance_cm)
{
    uint32_t elapsed = now - s->state_since;
    /* Deadlines take priority over a key arriving at the same instant. */
    if (s->state == SAFE_ENTRY && elapsed >= ENTRY_TIMEOUT_MS) {
        enter_state(s, SAFE_REARM, now);
        return;
    }
    if (s->state == SAFE_UNLOCKED && elapsed >= UNLOCK_TIME_MS) {
        enter_state(s, SAFE_REARM, now);
        return;
    }
    if (s->state == SAFE_ALARM && elapsed >= ALARM_TIME_MS) {
        enter_state(s, SAFE_COOLDOWN, now);
        return;
    }
    if (s->state == SAFE_COOLDOWN && elapsed >= COOLDOWN_TIME_MS) {
        s->failures = 0;
        enter_state(s, SAFE_REARM, now);
        return;
    }

    if (s->state == SAFE_STANDBY && new_distance) {
        if (valid_distance && distance_cm >= 2 && distance_cm <= PRESENCE_CM)
            s->close_count++;
        else
            s->close_count = 0;
        if (s->close_count >= 2) enter_state(s, SAFE_ENTRY, now);
        return;
    }
    if (s->state == SAFE_REARM && new_distance) {
        if (!valid_distance || distance_cm >= REARM_CM)
            s->away_count++;
        else
            s->away_count = 0;
        if (s->away_count >= 3) enter_state(s, SAFE_STANDBY, now);
        return;
    }
    if (s->state != SAFE_ENTRY || !key) return;

    if (key == '*') {
        clear_pin(s);
    } else if (key >= '0' && key <= '9') {
        s->wrong_pin = 0;
        if (s->length < PIN_LENGTH) s->entered[s->length++] = key;
        else s->overflow = 1; /* Never accept the first four digits of a longer PIN. */
    } else if (key == '#') {
        if (pin_matches(s)) {
            s->failures = 0;
            enter_state(s, SAFE_UNLOCKED, now);
        } else {
            s->failures++;
            clear_pin(s);
            if (s->failures >= MAX_FAILURES) enter_state(s, SAFE_ALARM, now);
            else s->wrong_pin = 1;
        }
    }
}

int safe_unlocked(const Safe *s) { return s->state == SAFE_UNLOCKED; }
int safe_alarm_on(const Safe *s) { return s->state == SAFE_ALARM; }
