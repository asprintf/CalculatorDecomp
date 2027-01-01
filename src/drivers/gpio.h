#ifndef GPIO_H
#define GPIO_H

/* gpio driver (18): save, restore, interrupt setup, commands and client wrappers. */

struct DrvReq;

int is_valid_slot_32(unsigned int slot);
int thunk_isrmgr_deinit(void);
void *drv_get_handle_18(void);
int drv_ioctl_18(struct DrvReq *req);
int drv18_cmd_3f5(unsigned int arg);
int drv18_cmd_3f4(unsigned int slot);
int drv18_cmd_3f2(unsigned int slot);
int drv18_cmd_3f0(unsigned int arg);
int drv18_cmd_3ee(unsigned int slot, unsigned int arg);
int drv18_cmd_3ea(unsigned int slot, unsigned int arg);
int drv18_cmd_3e9(unsigned int a, void *ptr);

#endif /* GPIO_H */
