#ifndef BOARD_H
#define BOARD_H
#include <stdint.h>

void board_init(void);
uint32_t board_millis(void);
void board_servo(unsigned int pulse_us);
void board_buzzer(int on);
void lcd_show(const char *line1, const char *line2);
char keypad_event(void);
/* Returns 1 once per completed measurement. valid=0 on timeout/invalid width. */
int sonar_poll(unsigned int *distance_cm, int *valid);
#endif
