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
void board_power_off(void);
int drv_broadcast_suspend(void);
unsigned int sha256_hw_test_reg8(unsigned int mask);
unsigned char idle_swap_sleep_mode(unsigned char val);
void board_nop(void);
void gpio_pins_28_27_output(void);
void idle_enable_sleep(int on);
void gpio_pin28_set(void);
void gpio_pin28_pulse(void);
void board_halt(void);
int drv_broadcast_cmd_102(void);
int drv_broadcast_resume(void);

#endif /* BOARD_H */
