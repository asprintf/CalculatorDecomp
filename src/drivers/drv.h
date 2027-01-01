#ifndef DRV_H
#define DRV_H

/* Driver manager: registration, open, close, commands and broadcasts. */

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
    unsigned char bytes_00[12];
    unsigned int shift;
    unsigned int field_10;
    unsigned int mult;
    unsigned int count;
    unsigned char bytes_1c[12];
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

void Drv_Common_Ioctl(unsigned int *drv, unsigned int *req);
int get_init_table_count(void);
struct DrvObj **get_var_8ba8_addr(void);
struct DrvObj *drv_open(unsigned int id, unsigned int sub_id);
struct DrvObj *drv_open_active(unsigned int id, unsigned int sub_id);
int drv_ioctl(struct DrvObj *drv, struct DrvReq *req);
int drv_get_u32_79(struct DrvObj *drv, unsigned int *out);
int drv_get_u32_78(struct DrvObj *drv, unsigned int *out);
int drv_cmd_6e_6f(struct DrvObj *drv, int flag);
int drv_cmd_2_3(struct DrvObj *drv, int flag);
int drv_close(struct DrvObj *drv);
unsigned char Drv_Query_Max_Cmd67(void);
void Drv_Broadcast_Request(const void *req_in, int reverse);
void drv_11cb0_cmd_82(unsigned int arg);
void drv_init_all(void);

#endif /* DRV_H */
