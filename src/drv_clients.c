/* CFLAGS: -Os -fno-strict-aliasing */
/* Lazy driver handle getters and fixed-code ioctl request wrappers. */

#include "drv.h"
#include "rom_misc.h"

extern unsigned int volatile g_var_a70c[];
extern unsigned int volatile g_arr_9420[];


/* 0x0000131C */
void *drv_get_handle_14(void)
{
    if (!g_drv_h_14)
        g_drv_h_14 = drv_open(14, -1);
    return g_drv_h_14;
}

/* 0x00001638 */
void *drv_get_handle_17(void)
{
    if (!g_drv_h_17)
        g_drv_h_17 = drv_open(17, -1);
    return g_drv_h_17;
}

/* 0x0000266C */
void *drv_get_handle_18(void)
{
    if (!g_arr_9420[5])
        g_arr_9420[5] = (unsigned int)drv_open(18, -1);
    return (void *)g_arr_9420[5];
}

/* 0x000026A0 */
int drv_ioctl_18(struct DrvReq *req)
{
    void *h = drv_get_handle_18();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

/* 0x00002E08 */
void *drv_get_handle_23(void)
{
    if (!g_drv_h_23)
        g_drv_h_23 = drv_open(23, -1);
    return g_drv_h_23;
}

/* 0x00002E3C */
int drv_ioctl_23(struct DrvReq *req)
{
    void *h = drv_get_handle_23();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

/* 0x00002EA0 */
unsigned int drv23_get_u32_3fd(void)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? req.arg0 : 0u;
}

/* 0x00002ED4 */
unsigned int drv23_get_u32_3fc(void)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? req.arg0 : 0u;
}

/* 0x00002F30 */
unsigned char drv23_get_u8_3fa(void)
{
    struct DrvReq req;
    req.cmd = 0x3FAu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? (unsigned char)req.arg0 : 0u;
}

/* 0x00002F64 */
unsigned short drv23_get_u16_3f4(void)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? (unsigned short)req.arg0 : 0u;
}

/* 0x00003048 */
unsigned int drv23_get_u32_3ec(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? req.arg0 : 0u;
}

/* 0x00003078 */
unsigned short drv23_get_u16_3eb(void)
{
    struct DrvReq req;
    req.cmd = 0x3EBu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? (unsigned short)req.arg0 : 0u;
}

/* 0x000030AC */
unsigned short drv23_get_u16_3ea(void)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    req.flags = 0;
    return drv_ioctl_23(&req) == 0 ? (unsigned short)req.arg0 : 0u;
}

/* 0x00003CE8 */
void *drv_get_handle_22(void)
{
    if (!g_drv_h_22)
        g_drv_h_22 = drv_open(22, -1);
    return g_drv_h_22;
}

/* 0x00003D1C */
int drv_ioctl_22(struct DrvReq *req)
{
    void *h = drv_get_handle_22();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

/* 0x00003D88 */
void drv22_set_u32_3ec(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.arg0 = val;
    drv_ioctl_22(&req);
}

/* 0x00005C58 */
void *drv_get_handle_24(void)
{
    if (!g_drv_h_24)
        g_drv_h_24 = drv_open(24, -1);
    return g_drv_h_24;
}

/* 0x00005C8C */
void drv24_cmd_3ef(void)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EFu;
        drv_ioctl(h, &req);
    }
}

/* 0x00005CC0 */
void drv24_cmd_3ee(void)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EEu;
        drv_ioctl(h, &req);
    }
}

/* 0x00005D34 */
void drv24_cmd_3ec(void)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3ECu;
        drv_ioctl(h, &req);
    }
}

/* 0x00007030 */
void *drv_get_handle_15(void)
{
    if (!g_var_a70c[1])
        g_var_a70c[1] = (unsigned int)drv_open(15, -1);
    return (void *)g_var_a70c[1];
}

/* 0x0000709C */
void drv15_cmd_3f9(void)
{
    struct DrvReq req;
    req.cmd = 0x3F9u;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x000070C8 */
unsigned int drv15_get_u32_3f8(void)
{
    struct DrvReq req;
    req.cmd = 0x3F8u;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007180 */
unsigned int drv15_get_u32_40a(void)
{
    struct DrvReq req;
    req.cmd = 0x40Au;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x000071B0 */
void drv15_cmd_40d(void)
{
    struct DrvReq req;
    req.cmd = 0x40Du;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x000071DC */
void drv15_cmd_40c(void)
{
    struct DrvReq req;
    req.cmd = 0x40Cu;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x00007268 */
unsigned int drv15_get_u32_408(void)
{
    struct DrvReq req;
    req.cmd = 0x408u;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007298 */
unsigned int drv15_get_u32_407(void)
{
    struct DrvReq req;
    req.cmd = 0x407u;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x000072C8 */
int drv15_is_zero_407(void)
{
    return drv15_get_u32_407() == 0;
}

/* 0x000072DC */
void drv15_cmd_404(void)
{
    struct DrvReq req;
    req.cmd = 0x404u;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x00007338 */
unsigned int drv15_get_u32_402(void)
{
    struct DrvReq req;
    req.cmd = 0x402u;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007368 */
unsigned char drv15_get_u8_406(void)
{
    struct DrvReq req;
    req.cmd = 0x406u;
    drv_ioctl(drv_get_handle_15(), &req);
    return (unsigned char)req.arg0;
}

/* 0x00007398 */
unsigned int drv15_get_u32_405(void)
{
    struct DrvReq req;
    req.cmd = 0x405u;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x000073F4 */
unsigned char drv15_get_u8_400(void)
{
    struct DrvReq req;
    req.cmd = 0x400u;
    drv_ioctl(drv_get_handle_15(), &req);
    return (unsigned char)req.arg0;
}

/* 0x0000744C */
unsigned int drv15_get_u32_3fe(void)
{
    struct DrvReq req;
    req.cmd = 0x3FEu;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x0000747C */
unsigned int drv15_get_u32_3fd(void)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x000074AC */
unsigned int drv15_get_u32_3fc(void)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x000074D8 */
unsigned int drv15_get_3fc_dispatch(void)
{
    if (g_var_a70c[0])
        return clk_get_3();
    return drv15_get_u32_3fc();
}

/* 0x000074F4 */
unsigned int drv15_get_u32_3fb(void)
{
    struct DrvReq req;
    req.cmd = 0x3FBu;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007524 */
unsigned int drv15_get_3fb_dispatch(void)
{
    if (g_var_a70c[0])
        return clk_get_2();
    return drv15_get_u32_3fb();
}

/* 0x00007540 */
unsigned int drv15_get_u32_3fa(void)
{
    struct DrvReq req;
    req.cmd = 0x3FAu;
    drv_ioctl(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007570 */
unsigned int drv15_get_3fa_dispatch(void)
{
    if (g_var_a70c[0])
        return clk_get_1();
    return drv15_get_u32_3fa();
}

/* 0x00007628 */
void drv15_cmd_3f2(void)
{
    struct DrvReq req;
    req.cmd = 0x3F2u;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x00007654 */
void drv15_set_u32_3f0(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F0u;
    req.arg0 = val;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x000076D4 */
void drv15_cmd_3ec(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x0000772C */
void drv15_cmd_3f4(void)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x00007754 */
void drv15_cmd_3f3(void)
{
    struct DrvReq req;
    req.cmd = 0x3F3u;
    drv_ioctl(drv_get_handle_15(), &req);
}

/* 0x000077EC */
void *drv_get_handle_25(void)
{
    if (!g_drv_h_25)
        g_drv_h_25 = drv_open(25, -1);
    return g_drv_h_25;
}

/* 0x00007820 */
int drv_ioctl_25(struct DrvReq *req)
{
    void *h = drv_get_handle_25();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

/* 0x0000792C */
void drv25_cmd_3ec(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.flags = 0;
    drv_ioctl_25(&req);
}

/* 0x000120A0 */
void *drv_get_handle_8(void)
{
    if (!g_drv_h_8)
        g_drv_h_8 = drv_open(8, -1);
    return g_drv_h_8;
}

/* 0x00012108 */
int drv8_cmd_3f4(unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    req.arg0 = arg;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

/* 0x000124A0 */
unsigned int drv8_get_u32_3f6(void)
{
    struct DrvReq req;
    req.cmd = 0x3F6u;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.arg0;
}

/* 0x00012540 */
unsigned int drv_align_down_12540(unsigned int addr)
{
    drv8_init_info_3e8();
    return addr & (~0u << g_drv_info_8364.shift);
}

/* 0x00012564 */
unsigned int drv_align_down_12564(unsigned int addr)
{
    drv8_init_info_3e8();
    return addr & -(g_drv_info_8364.mult << g_drv_info_8364.shift);
}

/* 0x000125C0 */
unsigned int drv_get_info_28(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.field_28;
}

/* 0x000125D8 */
unsigned int drv_get_info_18(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.count;
}

/* 0x000125F0 */
unsigned int drv_get_info_14(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.mult;
}

/* 0x00012638 */
unsigned int drv_get_shift_size(void)
{
    drv8_init_info_3e8();
    return 1u << g_drv_info_8364.shift;
}

/* 0x00012658 */
unsigned int drv_get_total_size(void)
{
    unsigned int m = drv_get_info_14();
    return m * drv_get_shift_size();
}

/* 0x000129C0 */
int drv20_cmd_410(unsigned int idx, unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x410u;
    req.arg0 = arg;
    drv_ioctl(drv20_open(idx), &req);
    return req.status;
}

/* 0x00012A30 */
int drv20_cmd_3fe(unsigned int idx)
{
    struct DrvReq req;
    req.cmd = 0x3FEu;
    drv_ioctl(drv20_open(idx), &req);
    return req.status;
}

/* 0x00012A94 */
int drv20_cmd_3fc(unsigned int idx, unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    req.arg0 = arg;
    drv_ioctl(drv20_open(idx), &req);
    return req.status;
}

/* 0x00012BC4 */
void *drv_get_handle_16(void)
{
    if (!g_drv_h_16)
        g_drv_h_16 = drv_open(16, -1);
    return g_drv_h_16;
}

/* 0x00012BF8 */
int drv16_cmd_3ee(void)
{
    struct DrvReq req;
    req.cmd = 0x3EEu;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

/* 0x00012C28 */
int drv16_cmd_3ed(void)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

/* 0x00012C58 */
int drv16_set_u32_3e8(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3E8u;
    req.arg1 = val;
    drv_ioctl(drv_get_handle_16(), &req);
    return req.status;
}

/* 0x000130AC */
int drv_11cb0_cmd_66(void)
{
    struct DrvReq req;
    req.cmd = 0x66u;
    req.flags = 0;
    Drv_Broadcast_Request(&req, 1);
    return req.status;
}

/* 0x000130DC */
int drv_11cb0_cmd_65(void)
{
    struct DrvReq req;
    req.cmd = 0x65u;
    req.flags = 0;
    Drv_Broadcast_Request(&req, 0);
    return req.status;
}

/* 0x00013108 */
int drv_11cb0_cmd_64(void)
{
    struct DrvReq req;
    req.cmd = 0x64u;
    req.flags = 0;
    Drv_Broadcast_Request(&req, 1);
    return req.status;
}

extern unsigned int g_var_dc00;

/* 0x00010FD4: cache model_init() clamped to 127 in g_var_dc00. */
unsigned int get_cached_clamp127(void)
{
    if (!g_var_dc00) {
        unsigned int v = model_init();
        g_var_dc00 = v;
        if (v > 127u)
            g_var_dc00 = 127u;
    }
    return g_var_dc00;
}

extern unsigned int g_wdog_state[];
extern unsigned int g_var_8390;

/* 0x0001317C: initialize SP805 watchdog timer (0x90060000) and IRQ handlers. */
int wdog_sp805_init(unsigned char flag)
{
    volatile unsigned int *wdog = (volatile unsigned int *)0x90060000u;

    g_wdog_state[0] = irq_table_get_handler(7u, 0u);
    g_wdog_state[1] = irq_table_get_handler(8u, 1u);
    ((unsigned char *)g_wdog_state)[8] = flag;
    if (g_wdog_state[3] != 0u) {
        g_var_8390 = 0u;
        ((unsigned char *)g_wdog_state)[8] = 0u;
    }
    if (!g_wdog_state[0])
        return -11;
    drv15_set_u32_3ea(13u);
    wdog[0xC00 / 4] = 0x1ACCE551u;
    wdog[0] = drv15_get_3fb_dispatch() << 2;
    wdog[2] = g_var_8390;
    wdog[0xC00 / 4] = 0u;
    return 0;
}

struct AuthTables {
    int use_dev;
    int mode;
    void *prod_root;
    void *dev_root;
    unsigned char *prod_entries;
    unsigned char *dev_entries;
};
extern struct AuthTables g_auth;

void *auth_get_root_table(void)
{
    if (g_auth.use_dev) {
        if (g_auth.dev_root)
            return g_auth.dev_root;
    }
    return g_auth.prod_root;
}

/* 0x00005C44: forget the cached handle of driver 24. */
void drv_clear_handle_24(void)
{
    g_drv_h_24 = 0;
}

/* 0x000077D8: forget the cached handle of driver 25. */
void drv_clear_handle_25(void)
{
    g_drv_h_25 = 0;
}

/* 0x0001208C: forget the cached handle of driver 8. */
void drv_clear_handle_8(void)
{
    g_drv_h_8 = 0;
}

/* 0x00012590 */
unsigned char drv_get_info_01(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.bytes_00[1];
}

/* 0x000125A8 */
unsigned char drv_get_info_00(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.bytes_00[0];
}

/* 0x00012608 */
unsigned char drv_get_info_24(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.bytes_1c[8];
}

/* 0x00012620 */
unsigned int drv_get_info_10(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.field_10;
}
