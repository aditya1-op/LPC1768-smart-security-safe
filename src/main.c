#include "board.h"
#include "safe_logic.h"

static void show_status(const Safe *s)
{
    char line[17] = "PIN:            ";
    unsigned int i;
    switch (s->state) {
    case SAFE_STANDBY:
        lcd_show("SYSTEM SECURED", "Approach to wake");
        break;
    case SAFE_ENTRY:
        if (s->wrong_pin) {
            line[0]='W'; line[1]='r'; line[2]='o'; line[3]='n'; line[4]='g';
            line[5]=' '; line[6]='P'; line[7]='I'; line[8]='N'; line[9]=' ';
            line[10]=(char)('0'+s->failures); line[11]='/'; line[12]=(char)('0'+MAX_FAILURES);
        } else if (s->overflow) {
            lcd_show("PIN TOO LONG", "Press * to clear");
            break;
        } else {
            for (i=0; i<s->length; i++) line[5+i]='*';
        }
        lcd_show("ENTER PIN THEN #", line);
        break;
    case SAFE_UNLOCKED:
        lcd_show("ACCESS GRANTED", "Auto relock on");
        break;
    case SAFE_ALARM:
        lcd_show("ACCESS BLOCKED", "Too many tries");
        break;
    case SAFE_COOLDOWN:
        lcd_show("PLEASE WAIT", "Lockout active");
        break;
    case SAFE_REARM:
        lcd_show("SYSTEM SECURED", "Move away first");
        break;
    }
}

int main(void)
{
    Safe safe;
    SafeState shown_state;
    unsigned int shown_length, shown_failed, shown_wrong, shown_overflow;
    unsigned int distance = 0;
    int valid = 0, new_sample;
    char key;

    board_init(); /* CMSIS startup must have called SystemInit before main. */
    safe_init(&safe, board_millis());
    shown_state = (SafeState)-1;
    shown_length = shown_failed = shown_wrong = shown_overflow = 99;

    while (1) {
        new_sample = sonar_poll(&distance, &valid);
        key = keypad_event();
        safe_step(&safe, board_millis(), key, new_sample, valid, distance);
        board_servo(safe_unlocked(&safe) ? SERVO_UNLOCK_US : SERVO_LOCK_US);
        board_buzzer(safe_alarm_on(&safe));
        if (shown_state != safe.state || shown_length != safe.length ||
            shown_failed != safe.failures || shown_wrong != safe.wrong_pin ||
            shown_overflow != safe.overflow) {
            show_status(&safe);
            shown_state = safe.state;
            shown_length = safe.length;
            shown_failed = safe.failures;
            shown_wrong = safe.wrong_pin;
            shown_overflow = safe.overflow;
        }
        /* No second-long blocking waits: all application deadlines are state based. */
    }
}
