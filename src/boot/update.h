#ifndef UPDATE_H
#define UPDATE_H

/* Software update over XMODEM, and the boot stage banner. */

unsigned int boot_seed_rand_chip_id(void);
const char *boot_stage_banner(void);
int boot_xmodem_download(unsigned int part, const char *name, int check_batt, int (*abort_cb)(void));
void thunk_memcpy(void *dst, const void *src, unsigned int len);
void thunk_memset(void *dst, int val, unsigned int len);
int boot_xmodem_update_nor(int check_batt, int (*abort_cb)(void));

#endif /* UPDATE_H */
