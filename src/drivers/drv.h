#ifndef DRV_H
#define DRV_H

/* Driver manager: registration, open, close, commands and broadcasts. */

#include "nucleus/nucleus.h"

/* Nucleus I/O driver control block (created by IOC_Create_Driver). */
struct NuDriver {
    struct NuNode created;       /* +0x00 */
    unsigned int pad_0c[2];      /* +0x0C */
    char name[8];                /* +0x14 */
    void *info;                  /* +0x1C: free for the driver's own use */
    unsigned int id;             /* +0x20: "IODR" while registered */
    void (*entry)();             /* +0x24 */
};

/* A request to a driver. Commands below 1000 are common ones (see Drv_Common_Ioctl), the rest belong to the
   driver. */
struct DrvReq {
    unsigned int cmd;
    unsigned int timeout;       /* in ms */
    int status;                 /* 0 or a negative error */
    unsigned int arg0;
    unsigned int arg1;
    unsigned int pad_14;
    unsigned int arg2;
    unsigned int len;           /* bytes to transfer */
    unsigned int done;          /* bytes transferred */
    void *buf;
};

/* Driver descriptor (the device table is in drv_table.c). init, present and ioctl are declared without
   parameters because not every driver takes them. */
struct Driver {
    int (*init)();              /* +0x00 */
    int (*close)();             /* +0x04 */
    int (*present)();           /* +0x08: returns 1 if the hardware exists */
    unsigned int registered;    /* +0x0C */
    unsigned int disabled;      /* +0x10 */
    unsigned int pools[2];      /* +0x14: memory pools given to init */
    unsigned int lock[2];       /* +0x1C: for TCT_Protect */
    struct NuDriver nu;         /* +0x24: nu.info points back to this descriptor */
    void *priv;                 /* +0x4C */
    unsigned int verbose;       /* +0x50 */
    unsigned int pad_54;        /* +0x54 */
    unsigned int field_58;      /* +0x58: copy of g_misc_id.field_08 */
    unsigned int reports_busy;  /* +0x5C: 1 if the driver answers command 103 */
    unsigned char pool_ids[2];  /* +0x60: pool table entries to take pools[] from */
    unsigned int id;            /* +0x64 */
    unsigned int sub_id;        /* +0x68 */
    const char *name;           /* +0x6C */
    void (*ioctl)();            /* +0x70 */
    unsigned int use_ext_nu;    /* +0x74: requests go to ext_nu instead of nu */
    unsigned int pad_78[2];     /* +0x78 */
    struct NuDriver *ext_nu;    /* +0x80 */
    unsigned int base;          /* +0x84: register base (serial ports only) */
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

/* The device table (drv_table.c) runs from start to end. */
extern struct Driver *g_init_tbl_start[];
extern struct Driver *g_init_tbl_end[];

void Drv_Common_Ioctl(struct NuDriver *nu, struct DrvReq *req);
int drv_table_count(void);
struct Driver **drv_table_start(void);
struct Driver *drv_open(unsigned int id, unsigned int sub_id);
struct Driver *drv_open_disabled(unsigned int id, unsigned int sub_id);
int drv_ioctl(struct Driver *drv, struct DrvReq *req);
int drv_get_periph_id(struct Driver *drv, unsigned int *out);
int drv_get_primecell_id(struct Driver *drv, unsigned int *out);
int drv_set_verbose(struct Driver *drv, int flag);
int drv_set_disabled(struct Driver *drv, int flag);
int drv_close(struct Driver *drv);
int drv_register_and_init(struct Driver *drv, unsigned int pool0, unsigned int pool1);
unsigned char Drv_Query_Max_Busy(void);
void Drv_Broadcast_Request(const void *req_in, int reverse);
void drv_broadcast_ready(unsigned int arg);
void drv_init_all(void);

#endif /* DRV_H */
