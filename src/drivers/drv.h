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

/* Device table helpers (src/hw_helpers.c) */
extern struct DrvObj **get_var_8ba8_addr(void);
extern int get_init_table_count(void);
extern void *obj_get_name(struct DrvObj *drv);

/* Device manager (src/drivers/drv_mgr.c) */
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

extern struct DrvObj *drv20_open(unsigned int arg);


void Drv_Broadcast_Request(const void *req_in, int reverse);
void Drv_Common_Ioctl(unsigned int *drv, unsigned int *req);
unsigned char Drv_Query_Max_Cmd67(void);
int RingBuf_Init(unsigned int *obj, unsigned int a2, unsigned int a3);
int RingBuf_Pop(unsigned int *rb, unsigned char *out);
int RingBuf_Push(unsigned int *rb, unsigned char byte);
void *auth_get_root_table(void);
int boot_read_drv24_image(unsigned int *ctx, unsigned int arg);
int boot_get_version_if_mode5(void);
void drv14_cmd_3ee(unsigned int arg);
void drv14_cmd_3ef(unsigned int arg);
unsigned int drv15_cmd_40d_409(void);
unsigned int drv15_get_3fa_dispatch(void);
unsigned int drv15_get_3fb_dispatch(void);
unsigned int drv15_get_3fc_dispatch(void);
unsigned int drv15_get_u32_402(void);
int drv15_is_zero_407(void);
void drv15_set_u32_3e9(unsigned int val);
void drv15_set_u32_3ea(unsigned int val);
void drv15_set_u32_3ed(unsigned int val);
void drv15_set_u32_401(unsigned int val);
unsigned char drv15_xfer_u8_403(unsigned int val);
int drv16_cmd_3ed(void);
void drv17_get_info_3e8(unsigned int *a1, unsigned int *a2, unsigned char *a3);
int drv18_cmd_3ea(unsigned int slot, unsigned int arg);
int drv18_cmd_3ee(unsigned int slot, unsigned int arg);
int drv18_cmd_3f0(unsigned int arg);
int drv18_cmd_3f5(unsigned int arg);
unsigned int drv22_get_u32_3ed(void);
void drv22_set_pair_3e9(unsigned int a, unsigned int b);
void drv22_set_u32_3ec(unsigned int val);
int drv23_cmd_3ed(void *ptr);
int drv23_cmd_3fe(void *ptr);
unsigned int drv23_get_u32_3ec(void);
unsigned int drv23_get_u32_3fc(void);
unsigned int drv23_get_u32_3fd(void);
unsigned char drv23_get_u8_3fa(void);
int drv7_cmd_3ea_write_str(unsigned int idx, const char *s);
int drv7_cmd_3ec_read(unsigned int idx, void *out);
int drv7_cmd_3ed_check(unsigned int idx);
int drv7_get_config_32(unsigned int idx, void *dst);
int drv7_set_config_32(unsigned int idx, const void *src);
int drv8_cmd_3e9(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4, unsigned short *p, unsigned int a6);
void drv8_init_info_3e8(void);
int drv_11cb0_cmd_64(void);
void drv_11cb0_cmd_82(unsigned int arg);
unsigned int drv_align_down_12540(unsigned int addr);
unsigned int drv_align_down_12564(unsigned int addr);
unsigned int drv_get_u8_13(void);
void drv_init_all(void);
unsigned int get_cached_clamp127(void);
int nand_erase_block(unsigned int tag, unsigned int addr, unsigned int arg2);
int nand_find_erased_page(unsigned int addr);
int nand_read_skip_bad(unsigned char *dst, int len, unsigned int addr, unsigned int pct_start, unsigned char pct_end, void (*progress_cb)(unsigned short));
int nand_read_units(unsigned int addr, void *dst, unsigned int len);
int nand_write_skip_bad(const unsigned char *buf, unsigned int len, unsigned int addr);
int nand_write_units(unsigned int addr, const void *src, unsigned int len);
void sha256_hash(const unsigned char *data, unsigned int len, void *out, unsigned int *out_len);
int spi_nand_program_page(unsigned int addr, unsigned int data, unsigned char *oob, unsigned int magic, int mode);
int spi_nand_read_full_page(unsigned int addr, void *buf, int quad);
int spi_nand_read_otp_page1(void *buf);
int spi_nand_read_page_bytes(unsigned int addr, void *buf, unsigned int col, unsigned int len, int quad);
int spi_nand_read_page_ecc(unsigned int addr, void *buf, unsigned int unused, int quad);
unsigned int spi_nand_read_status_ecc(void);
int spi_nand_unlock_blocks(void);
int spi_nand_wait_ready(unsigned int timeout);
int wdog_sp805_init(unsigned char flag);

#endif /* DRV_H */
