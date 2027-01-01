#ifndef BOARD_H
#define BOARD_H

/* Board GPIO pins, idle measurement and driver broadcasts. */

void nop_12e7c(void);
void drv15_enable_10(void);
void gpio_pin28_clr(void);
void gpio_pin27_set(void);
void gpio_pin27_clr(void);
void pmu_idle_measure_cb(void);
void gpio_pin28_enable_if_flag(void);
void gpio_pin28_reset_12(void);
int drv_11cb0_cmd_64(void);

#endif /* BOARD_H */
