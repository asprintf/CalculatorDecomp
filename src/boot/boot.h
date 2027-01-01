#ifndef BOOT_H
#define BOOT_H

/* Main boot flow: reboot, recovery, option keys, NAND check and memory pools. */

void boot_fatal_error_hook(const char *file);
void thunk_wdog_disable_a(void);
void thunk_wdog_disable_b(void);
void boot_stop_until_on_key(void);
void boot_set_ship_mode(int on);
int boot_wait_on_key_reset(void);
void boot_set_progress(int val);
void boot_set_lock_preset(unsigned int arg);
void boot_print_option(void);
void boot_enter_recovery(void);
void boot_run_mf_code(void);
void boot_init_dram_table(void);
int boot_sdram_memtest(void);
unsigned short boot_read_bootdata(void);
void boot_apply_bootdata(void);
void boot_xmodem_update_or_reboot(unsigned int part, const char *name);
void boot_mfg_install_msg(void);
void boot_check_nand(void);
void boot_maybe_start_wdog(void);
void boot_print_percent(unsigned short pct);
int sys_create_mem_pools(void *sysmem_base);

#endif /* BOOT_H */
