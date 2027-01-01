#ifndef BOOT_MONITOR_H
#define BOOT_MONITOR_H

/* Task that turns the calculator off when the battery is empty or ctrl and ON are pressed. */

void boot_mon_start(void);
void boot_mon_stop(void);
void boot_mon_task(void);
void boot_print_shutdown_reason(void);
int on_key_held(void);
int off_keys_held(void);

#endif /* BOOT_MONITOR_H */
