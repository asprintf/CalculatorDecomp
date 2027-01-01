#ifndef BOARD_H
#define BOARD_H

/* Board GPIO pins, sleep while idle, and suspend and resume broadcasts. */

void sha256_clock_off(void);
void sha256_clock_on(void);
void gpio_pin28_clr(void);
void gpio_pin27_set(void);
void gpio_pin27_clr(void);
void idle_enter_cb(void);
void idle_exit_cb(void);
void gpio_pin28_reset_12(void);
int drv_broadcast_suspend(void);

#endif /* BOARD_H */
