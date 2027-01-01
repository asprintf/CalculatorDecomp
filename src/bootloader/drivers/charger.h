#ifndef CHARGER_H
#define CHARGER_H

/* Battery charger and USB power. */

int charger_init(void);
int thunk_charger_init(void);
int usb_bus_voltage(void);
void charger_set_enabled(int on);
void boot_set_ship_mode_ti(int on);
int usb_cable_is_connected(void);

#endif /* CHARGER_H */
