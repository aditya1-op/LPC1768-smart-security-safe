#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "safe_logic.h"

static void presence(Safe *s, uint32_t now)
{
    safe_step(s, now, 0, 1, 1, 10);
    safe_step(s, now + 70, 0, 1, 1, 10);
    assert(s->state == SAFE_ENTRY);
}

static void submit(Safe *s, uint32_t now, const char *pin)
{
    while (*pin) safe_step(s, now++, *pin++, 0, 0, 0);
    safe_step(s, now, '#', 0, 0, 0);
}

static void away(Safe *s, uint32_t now)
{
    unsigned int i;
    for (i=0; i<3; i++) safe_step(s, now+i*70, 0, 1, 1, 40);
    assert(s->state == SAFE_STANDBY);
}

int main(void)
{
    Safe s;
    uint32_t base;
    unsigned int i;
    safe_init(&s, 0);
    assert(!safe_unlocked(&s) && !safe_alarm_on(&s));
    safe_step(&s, 70, 0, 1, 0, 0);
    assert(s.state == SAFE_STANDBY);
    safe_step(&s, 140, 0, 1, 1, 10);
    safe_step(&s, 210, 0, 1, 1, 30);
    assert(s.close_count == 0);
    presence(&s, 300);
    submit(&s, 500, "1234");
    assert(safe_unlocked(&s));
    base = s.state_since;
    safe_step(&s, base+UNLOCK_TIME_MS-1, 0, 0, 0, 0);
    assert(safe_unlocked(&s));
    safe_step(&s, base+UNLOCK_TIME_MS, 0, 0, 0, 0);
    assert(s.state == SAFE_REARM && !safe_unlocked(&s));
    for (i=0; i<5; i++) safe_step(&s, 6000+i*70, 0, 1, 1, 22);
    assert(s.state == SAFE_REARM); /* Hysteresis: 20..24 cm does not re-arm. */
    away(&s, 7000);
    presence(&s, 7300);
    submit(&s, 7400, "12345");
    assert(s.failures == 1 && !safe_unlocked(&s));
    safe_step(&s, s.state_since+ENTRY_TIMEOUT_MS, 0, 0, 0, 0);
    assert(s.state == SAFE_REARM && s.failures == 1);
    away(&s, 24000);
    presence(&s, 24500);
    submit(&s, 24700, "9999");
    assert(s.failures == 2);
    submit(&s, 24800, "0000");
    assert(safe_alarm_on(&s) && !safe_unlocked(&s));
    base=s.state_since;
    submit(&s, base+100, "1234");
    assert(safe_alarm_on(&s)); /* PIN cannot bypass lockout. */
    safe_step(&s, base+ALARM_TIME_MS, 0, 0, 0, 0);
    assert(s.state == SAFE_COOLDOWN && !safe_alarm_on(&s));
    base=s.state_since;
    safe_step(&s, base+COOLDOWN_TIME_MS-1, '#', 1, 1, 10);
    assert(s.state == SAFE_COOLDOWN);
    safe_step(&s, base+COOLDOWN_TIME_MS, 0, 0, 0, 0);
    assert(s.state == SAFE_REARM && s.failures == 0);

    /* Clear resets input only; correct PIN resets consecutive failures. */
    safe_init(&s, 0); presence(&s, 0);
    submit(&s, 100, "1111");
    safe_step(&s, 200, '9', 0, 0, 0);
    safe_step(&s, 201, '*', 0, 0, 0);
    assert(s.length == 0 && s.failures == 1);
    submit(&s, 300, "1234");
    assert(safe_unlocked(&s) && s.failures == 0);

    /* Deadline wins over a simultaneous valid submit. */
    safe_init(&s, 0); presence(&s, 0);
    for (i=0; i<4; i++) safe_step(&s, 100+i, "1234"[i], 0, 0, 0);
    safe_step(&s, 70+ENTRY_TIMEOUT_MS, '#', 0, 0, 0);
    assert(!safe_unlocked(&s) && s.state == SAFE_REARM);

    /* Unsigned elapsed-time arithmetic across the 32-bit millisecond wrap. */
    safe_init(&s, UINT32_MAX-200);
    presence(&s, UINT32_MAX-150);
    base=s.state_since;
    safe_step(&s, base+ENTRY_TIMEOUT_MS-1, 0, 0, 0, 0);
    assert(s.state == SAFE_ENTRY);
    safe_step(&s, base+ENTRY_TIMEOUT_MS, 0, 0, 0, 0);
    assert(s.state == SAFE_REARM);
    /* Missing echoes re-arm detection but can never grant access. */
    for (i=0; i<3; i++) safe_step(&s, 20000+i*70, 0, 1, 0, 0);
    assert(s.state == SAFE_STANDBY);
    for (i=0; i<10; i++) safe_step(&s, 21000+i*70, '#', 1, 0, 0);
    assert(s.state == SAFE_STANDBY && !safe_unlocked(&s));

    /* Partial submission is an attempt; non-numeric keys do not change input. */
    safe_init(&s, 0); presence(&s, 0);
    safe_step(&s, 100, 'A', 0, 0, 0);
    assert(s.length == 0);
    submit(&s, 200, "12");
    assert(s.failures == 1 && !safe_unlocked(&s));
    safe_step(&s, 300, '*', 0, 0, 0);
    assert(s.failures == 1 && !s.wrong_pin && !s.overflow);

    /* Unlock deadline also behaves correctly over a millisecond wrap. */
    safe_init(&s, UINT32_MAX-1000); presence(&s, UINT32_MAX-900);
    submit(&s, UINT32_MAX-500, "1234");
    assert(safe_unlocked(&s));
    base=s.state_since;
    safe_step(&s, base+UNLOCK_TIME_MS, 0, 0, 0, 0);
    assert(s.state == SAFE_REARM && !safe_unlocked(&s));
    puts("PASS: authentication, overflow, timeout, auto-relock, lockout, re-arm and timer wrap");
    return 0;
}
