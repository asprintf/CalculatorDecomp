#ifndef BATTERY_H
#define BATTERY_H

/* Battery checks and power off. */

void decomp_finish(void);
void decomp_init(unsigned int *p, unsigned int val);
void boot_print_device_id(void);
int batt_is_low(void);
int batt_is_ok(void);
int on_key_is_pressed(void);
void on_key_wait_release(void);
void boot_power_off(void);
void boot_check_battery(void);

#endif /* BATTERY_H */
