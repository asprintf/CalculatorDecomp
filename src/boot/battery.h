#ifndef BATTERY_H
#define BATTERY_H

/* Battery checks and power off. */

void nop_f120(void);
void zero_160_set_88(unsigned int *p, unsigned int val);
void boot_print_device_id(void);
int batt_is_low(void);
int batt_is_ok(void);
int pmu_flag_7180_is_zero(void);
void wait_pmu_flag_7180(void);
void boot_power_off(void);

#endif /* BATTERY_H */
