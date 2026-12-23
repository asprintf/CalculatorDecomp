#ifndef DRV_H
#define DRV_H

/* Shared device manager and driver-client types, globals, and prototypes. */

struct DrvReq {
    unsigned int cmd;
    unsigned int flags;
    int status;
    unsigned int arg0;
    unsigned int arg1;
    unsigned int field_14;
    unsigned int arg2;
    unsigned int arg3;
    unsigned int out0;
    unsigned int in1;
};

struct DrvObj {
    unsigned int pad0[2];
    int (*open_fn)(struct DrvObj *drv);
    unsigned int nu_drv;
    int is_open;
    unsigned int pad1[20];
    unsigned int id;
    unsigned int sub_id;
};

struct DrvInfo8364 {
    unsigned int pad[3];
    unsigned int shift;
    unsigned int pad2;
    unsigned int mult;
    unsigned int count;
    unsigned int pad3[3];
    unsigned int field_28;
};

/* Cached driver handles (volatile so getters match ROM reloads) */
extern void * volatile g_drv_h_8;
extern void * volatile g_drv_h_14;
extern void * volatile g_drv_h_15;
extern void * volatile g_drv_h_16;
extern void * volatile g_drv_h_17;
extern void * volatile g_drv_h_18;
extern void * volatile g_drv_h_22;
extern void * volatile g_drv_h_23;
extern void * volatile g_drv_h_24;
extern void * volatile g_drv_h_25;
extern struct DrvInfo8364 g_drv_info_8364;

/* Device table helpers (src/hw_helpers.c) */
extern struct DrvObj **get_var_8ba8_addr(void);
extern int get_init_table_count(void);
extern void *obj_get_name(struct DrvObj *drv);

/* Device manager (src/drv_mgr.c) */
struct DrvObj *drv_open(unsigned int id, unsigned int sub_id);
struct DrvObj *drv_open_active(unsigned int id, unsigned int sub_id);
int drv_ioctl(struct DrvObj *drv, struct DrvReq *req);
int drv_get_u32_79(struct DrvObj *drv, unsigned int *out);
int drv_get_u32_78(struct DrvObj *drv, unsigned int *out);
int drv_cmd_6e_6f(struct DrvObj *drv, int flag);
int drv_cmd_2_3(struct DrvObj *drv, int flag);
int drv_close(struct DrvObj *drv);

/* Client wrappers (src/drv_clients.c) */
void *drv_get_handle_14(void);
void *drv_get_handle_17(void);
void *drv_get_handle_18(void);
int drv_ioctl_18(struct DrvReq *req);
void *drv_get_handle_23(void);
int drv_ioctl_23(struct DrvReq *req);
unsigned short drv23_get_u16_3eb(void);
unsigned short drv23_get_u16_3ea(void);
void *drv_get_handle_22(void);
int drv_ioctl_22(struct DrvReq *req);
void *drv_get_handle_24(void);
void *drv_get_handle_15(void);
unsigned int drv15_get_u32_40a(void);
void drv15_cmd_40d(void);
void drv15_cmd_404(void);
void *drv_get_handle_25(void);
int drv_ioctl_25(struct DrvReq *req);
void *drv_get_handle_8(void);
unsigned int drv8_cmd_3ef(unsigned int a, unsigned int b);
int drv8_cmd_3ed(unsigned int a, unsigned int b);
unsigned int drv_get_info_28(void);
unsigned int drv_get_info_18(void);
unsigned int drv_get_info_14(void);
unsigned int drv_get_shift_size(void);
unsigned int drv_get_total_size(void);
void *drv_get_handle_16(void);

extern struct DrvObj *call_11578_20(unsigned int arg);

#endif /* DRV_H */
