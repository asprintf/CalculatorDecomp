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
    int (*is_present)(struct DrvObj *drv);
    unsigned int nu_drv;
    int disabled;
    unsigned int pad1[20];
    unsigned int id;
    unsigned int sub_id;
};

struct NandInfo {
    unsigned char bytes_00[12];
    unsigned int page_shift;
    unsigned int spare_size;
    unsigned int pages_per_block;
    unsigned int block_count;
    unsigned char bytes_1c[12];
    const char *name;
};

/* Cached driver handles (volatile so getters match ROM reloads) */
extern void * volatile g_nand_handle;
extern void * volatile g_crypt_sha_handle;
extern void * volatile g_sfc_handle;
extern void * volatile g_efuse_handle;
extern void * volatile g_sdram_handle;
extern void * volatile g_mf_handle;
extern void * volatile g_nand_part_handle;
extern void * volatile g_ptt_handle;
extern struct NandInfo g_nand_info;

void Drv_Common_Ioctl(unsigned int *drv, unsigned int *req);
int drv_table_count(void);
struct DrvObj **drv_table_start(void);
struct DrvObj *drv_open(unsigned int id, unsigned int sub_id);
struct DrvObj *drv_open_disabled(unsigned int id, unsigned int sub_id);
int drv_ioctl(struct DrvObj *drv, struct DrvReq *req);
int drv_get_periph_id(struct DrvObj *drv, unsigned int *out);
int drv_get_primecell_id(struct DrvObj *drv, unsigned int *out);
int drv_set_verbose(struct DrvObj *drv, int flag);
int drv_set_disabled(struct DrvObj *drv, int flag);
int drv_close(struct DrvObj *drv);
unsigned char Drv_Query_Max_Busy(void);
void Drv_Broadcast_Request(const void *req_in, int reverse);
void drv_broadcast_ready(unsigned int arg);
void drv_init_all(void);

#endif /* DRV_H */
