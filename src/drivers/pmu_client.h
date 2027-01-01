#ifndef PMU_CLIENT_H
#define PMU_CLIENT_H

/* Client wrappers for the PMU driver (15). */

void *drv_get_handle_15(void);
unsigned int drv15_get_u32_40a(void);
void drv15_cmd_40d(void);
unsigned int drv15_cmd_40d_409(void);
int drv15_is_zero_407(void);
void drv15_cmd_404(void);
unsigned char drv15_xfer_u8_403(unsigned int val);
unsigned int drv15_get_u32_402(void);
void drv15_set_u32_401(unsigned int val);
unsigned int drv15_get_3fc_dispatch(void);
unsigned int drv15_get_3fb_dispatch(void);
unsigned int drv15_get_3fa_dispatch(void);
unsigned char TI_PMU_wakeupStatus(void);
void drv15_set_u32_3ed(unsigned int val);
void drv15_set_u32_3ea(unsigned int val);
void drv15_set_u32_3e9(unsigned int val);

#endif /* PMU_CLIENT_H */
