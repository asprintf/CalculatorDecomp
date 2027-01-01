#ifndef LOADER_H
#define LOADER_H

/* Boot loader: start-up, hooks for the shared boot code, and the choice of what to start. */

struct BootState {
    int animating;
    int print_progress;       /* also print each boot step */
};

extern struct BootState g_boot_state;
extern unsigned int g_main_thread;
extern void *g_sysmem_base;
extern unsigned int g_nocache_pool[28];
extern unsigned int g_fbsys_pool[24];

void boot_progress_nop(unsigned short percent);
void boot_info_init(void);
void boot_stop_animation(void);
void boot_start_animation(void);
void boot_check_dev_cert(void);
void boot_show_dev_mode(void);
int boot_return_0(void);
void *boot_main_task(void *arg);

/* parts that boot_choose_part can ask for */
#define BOOT_PART_OS             5
#define BOOT_PART_INSTALLER      6
#define BOOT_PART_INSTALLER_2    7
#define BOOT_PART_DIAGS          9

int boot_info_get_last_mode(void);
void boot_info_reset(void);
void boot_read_wakeup(void);
int boot_choose_part(void);
int dev_cert_matches_device(void);

#endif /* LOADER_H */
