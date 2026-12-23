/* Lazy driver handle getters and fixed-code ioctl request wrappers. */

struct DrvReq {
    unsigned int cmd;
    unsigned int flags;
    int status;
    unsigned int arg0;
    unsigned int arg1;
    unsigned int pad[5];
};

struct DrvInfo8364 {
    unsigned int pad[3];
    unsigned int shift;
    unsigned int pad2;
    unsigned int count;
    unsigned int mult;
    unsigned int pad3[3];
    unsigned int field_28;
};

extern void *g_drv_h_14;
extern void *g_drv_h_17;
extern void *g_drv_h_18;
extern void *g_drv_h_23;
extern void *g_drv_h_22;
extern void *g_drv_h_24;
extern void *g_drv_h_15;
extern void *g_drv_h_25;
extern void *g_drv_h_8;
extern void *g_drv_h_16;
extern unsigned int g_var_a70c;
extern struct DrvInfo8364 g_drv_info_8364;

extern void *sub_00011578(int id, int arg);
extern void sub_000119B4(void *h, struct DrvReq *req);
extern void sub_00011CB0(struct DrvReq *req, int flag);
extern void *call_11578_20(unsigned int arg);
extern void sub_000124D0(void);
extern unsigned int sub_00007018(void);
extern unsigned int sub_00007020(void);
extern unsigned int sub_00007028(void);

/* 0x0000131C */
void *drv_get_handle_14(void)
{
    if (!g_drv_h_14)
        g_drv_h_14 = sub_00011578(14, -1);
    return g_drv_h_14;
}

/* 0x00001638 */
void *drv_get_handle_17(void)
{
    if (!g_drv_h_17)
        g_drv_h_17 = sub_00011578(17, -1);
    return g_drv_h_17;
}

/* 0x0000266C */
void *drv_get_handle_18(void)
{
    if (!g_drv_h_18)
        g_drv_h_18 = sub_00011578(18, -1);
    return g_drv_h_18;
}

/* 0x000026A0 */
int drv_ioctl_18(struct DrvReq *req)
{
    void *h = drv_get_handle_18();
    if (!h)
        return -6;
    sub_000119B4(h, req);
    return req->status;
}

/* 0x00002E08 */
void *drv_get_handle_23(void)
{
    if (!g_drv_h_23)
        g_drv_h_23 = sub_00011578(23, -1);
    return g_drv_h_23;
}

/* 0x00002E3C */
int drv_ioctl_23(struct DrvReq *req)
{
    void *h = drv_get_handle_23();
    if (!h)
        return -6;
    sub_000119B4(h, req);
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
        g_drv_h_22 = sub_00011578(22, -1);
    return g_drv_h_22;
}

/* 0x00003D1C */
int drv_ioctl_22(struct DrvReq *req)
{
    void *h = drv_get_handle_22();
    if (!h)
        return -6;
    sub_000119B4(h, req);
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
        g_drv_h_24 = sub_00011578(24, -1);
    return g_drv_h_24;
}

/* 0x00005C8C */
void drv24_cmd_3ef(void)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EFu;
        sub_000119B4(h, &req);
    }
}

/* 0x00005CC0 */
void drv24_cmd_3ee(void)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EEu;
        sub_000119B4(h, &req);
    }
}

/* 0x00005D34 */
void drv24_cmd_3ec(void)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3ECu;
        sub_000119B4(h, &req);
    }
}

/* 0x00007030 */
void *drv_get_handle_15(void)
{
    if (!g_drv_h_15)
        g_drv_h_15 = sub_00011578(15, -1);
    return g_drv_h_15;
}

/* 0x0000709C */
void drv15_cmd_3f9(void)
{
    struct DrvReq req;
    req.cmd = 0x3F9u;
    sub_000119B4(drv_get_handle_15(), &req);
}

/* 0x000070C8 */
unsigned int drv15_get_u32_3f8(void)
{
    struct DrvReq req;
    req.cmd = 0x3F8u;
    sub_000119B4(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007180 */
unsigned int drv15_get_u32_40a(void)
{
    struct DrvReq req;
    req.cmd = 0x40Au;
    sub_000119B4(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x000071B0 */
void drv15_cmd_40d(void)
{
    struct DrvReq req;
    req.cmd = 0x40Du;
    sub_000119B4(drv_get_handle_15(), &req);
}

/* 0x000071DC */
void drv15_cmd_40c(void)
{
    struct DrvReq req;
    req.cmd = 0x40Cu;
    sub_000119B4(drv_get_handle_15(), &req);
}

/* 0x00007268 */
unsigned int drv15_get_u32_408(void)
{
    struct DrvReq req;
    req.cmd = 0x408u;
    sub_000119B4(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007298 */
unsigned int drv15_get_u32_407(void)
{
    struct DrvReq req;
    req.cmd = 0x407u;
    sub_000119B4(drv_get_handle_15(), &req);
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
    sub_000119B4(drv_get_handle_15(), &req);
}

/* 0x00007338 */
unsigned int drv15_get_u32_402(void)
{
    struct DrvReq req;
    req.cmd = 0x402u;
    sub_000119B4(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007368 */
unsigned char drv15_get_u8_406(void)
{
    struct DrvReq req;
    req.cmd = 0x406u;
    sub_000119B4(drv_get_handle_15(), &req);
    return (unsigned char)req.arg0;
}

/* 0x00007398 */
unsigned int drv15_get_u32_405(void)
{
    struct DrvReq req;
    req.cmd = 0x405u;
    sub_000119B4(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x000073F4 */
unsigned char drv15_get_u8_400(void)
{
    struct DrvReq req;
    req.cmd = 0x400u;
    sub_000119B4(drv_get_handle_15(), &req);
    return (unsigned char)req.arg0;
}

/* 0x0000744C */
unsigned int drv15_get_u32_3fe(void)
{
    struct DrvReq req;
    req.cmd = 0x3FEu;
    sub_000119B4(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x0000747C */
unsigned int drv15_get_u32_3fd(void)
{
    struct DrvReq req;
    req.cmd = 0x3FDu;
    sub_000119B4(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x000074AC */
unsigned int drv15_get_u32_3fc(void)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    sub_000119B4(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x000074D8 */
unsigned int drv15_get_3fc_dispatch(void)
{
    if (g_var_a70c)
        return sub_00007018();
    return drv15_get_u32_3fc();
}

/* 0x000074F4 */
unsigned int drv15_get_u32_3fb(void)
{
    struct DrvReq req;
    req.cmd = 0x3FBu;
    sub_000119B4(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007524 */
unsigned int drv15_get_3fb_dispatch(void)
{
    if (g_var_a70c)
        return sub_00007020();
    return drv15_get_u32_3fb();
}

/* 0x00007540 */
unsigned int drv15_get_u32_3fa(void)
{
    struct DrvReq req;
    req.cmd = 0x3FAu;
    sub_000119B4(drv_get_handle_15(), &req);
    return req.arg0;
}

/* 0x00007570 */
unsigned int drv15_get_3fa_dispatch(void)
{
    if (g_var_a70c)
        return sub_00007028();
    return drv15_get_u32_3fa();
}

/* 0x00007628 */
void drv15_cmd_3f2(void)
{
    struct DrvReq req;
    req.cmd = 0x3F2u;
    sub_000119B4(drv_get_handle_15(), &req);
}

/* 0x00007654 */
void drv15_set_u32_3f0(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3F0u;
    req.arg0 = val;
    sub_000119B4(drv_get_handle_15(), &req);
}

/* 0x000076D4 */
void drv15_cmd_3ec(void)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    sub_000119B4(drv_get_handle_15(), &req);
}

/* 0x0000772C */
void drv15_cmd_3f4(void)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    sub_000119B4(drv_get_handle_15(), &req);
}

/* 0x00007754 */
void drv15_cmd_3f3(void)
{
    struct DrvReq req;
    req.cmd = 0x3F3u;
    sub_000119B4(drv_get_handle_15(), &req);
}

/* 0x000077EC */
void *drv_get_handle_25(void)
{
    if (!g_drv_h_25)
        g_drv_h_25 = sub_00011578(25, -1);
    return g_drv_h_25;
}

/* 0x00007820 */
int drv_ioctl_25(struct DrvReq *req)
{
    void *h = drv_get_handle_25();
    if (!h)
        return -6;
    sub_000119B4(h, req);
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
        g_drv_h_8 = sub_00011578(8, -1);
    return g_drv_h_8;
}

/* 0x00012108 */
int drv8_cmd_3f4(unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    req.arg0 = arg;
    sub_000119B4(drv_get_handle_8(), &req);
    return req.status;
}

/* 0x000124A0 */
unsigned int drv8_get_u32_3f6(void)
{
    struct DrvReq req;
    req.cmd = 0x3F6u;
    sub_000119B4(drv_get_handle_8(), &req);
    return req.arg0;
}

/* 0x00012540 */
unsigned int drv_align_down_12540(unsigned int addr)
{
    sub_000124D0();
    return addr & (~0u << g_drv_info_8364.shift);
}

/* 0x00012564 */
unsigned int drv_align_down_12564(unsigned int addr)
{
    sub_000124D0();
    return addr & -(g_drv_info_8364.mult << g_drv_info_8364.shift);
}

/* 0x000125C0 */
unsigned int drv_get_info_28(void)
{
    sub_000124D0();
    return g_drv_info_8364.field_28;
}

/* 0x000125D8 */
unsigned int drv_get_info_18(void)
{
    sub_000124D0();
    return g_drv_info_8364.count;
}

/* 0x000125F0 */
unsigned int drv_get_info_14(void)
{
    sub_000124D0();
    return g_drv_info_8364.mult;
}

/* 0x00012638 */
unsigned int drv_get_shift_size(void)
{
    sub_000124D0();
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
    sub_000119B4(call_11578_20(idx), &req);
    return req.status;
}

/* 0x00012A30 */
int drv20_cmd_3fe(unsigned int idx)
{
    struct DrvReq req;
    req.cmd = 0x3FEu;
    sub_000119B4(call_11578_20(idx), &req);
    return req.status;
}

/* 0x00012A94 */
int drv20_cmd_3fc(unsigned int idx, unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x3FCu;
    req.arg0 = arg;
    sub_000119B4(call_11578_20(idx), &req);
    return req.status;
}

/* 0x00012BC4 */
void *drv_get_handle_16(void)
{
    if (!g_drv_h_16)
        g_drv_h_16 = sub_00011578(16, -1);
    return g_drv_h_16;
}

/* 0x00012BF8 */
int drv16_cmd_3ee(void)
{
    struct DrvReq req;
    req.cmd = 0x3EEu;
    sub_000119B4(drv_get_handle_16(), &req);
    return req.status;
}

/* 0x00012C28 */
int drv16_cmd_3ed(void)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    sub_000119B4(drv_get_handle_16(), &req);
    return req.status;
}

/* 0x00012C58 */
int drv16_set_u32_3e8(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3E8u;
    req.arg1 = val;
    sub_000119B4(drv_get_handle_16(), &req);
    return req.status;
}

/* 0x000130AC */
int drv_11cb0_cmd_66(void)
{
    struct DrvReq req;
    req.cmd = 0x66u;
    req.flags = 0;
    sub_00011CB0(&req, 1);
    return req.status;
}

/* 0x000130DC */
int drv_11cb0_cmd_65(void)
{
    struct DrvReq req;
    req.cmd = 0x65u;
    req.flags = 0;
    sub_00011CB0(&req, 0);
    return req.status;
}

/* 0x00013108 */
int drv_11cb0_cmd_64(void)
{
    struct DrvReq req;
    req.cmd = 0x64u;
    req.flags = 0;
    sub_00011CB0(&req, 1);
    return req.status;
}
