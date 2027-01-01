#ifndef POWER_WAIT_H
#define POWER_WAIT_H

/* Wait for external power when the battery is too low. */

int batt_needs_power(void);
int vbus_is_present(void);
void boot_wait_for_power(void);

#endif /* POWER_WAIT_H */
