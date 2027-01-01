/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* MEMC-FTDDR3030 driver (22): SDRAM controller setup and size. */

#include "sdram.h"
#include "drv.h"
#include "libc.h"
#include "model.h"
#include "nucleus/nucleus.h"
#include "timer.h"

extern volatile unsigned int g_sdram_ctrl[];
extern unsigned int g_sdram_init_table[];
extern const unsigned int g_table_3a40[6];

unsigned int get_table_3a40(unsigned int idx)
{
    if (idx <= 5u)
        return g_table_3a40[idx];
    return 0;
}

/* compute total SDRAM size from FTDDR3030 reg +0x10. */
unsigned int sdram_total_size(void)
{
    unsigned int reg = g_sdram_ctrl[4];
    unsigned int sz = get_table_3a40(reg & 7u);
    if (reg & 0x10000u)
        sz += get_table_3a40((reg & 0x700u) >> 8);
    return sz;
}

/* read bit 8 of SDRAM controller register +0x04. */
int sdram_get_reg4_bit8(void *unused)
{
    (void)unused;
    return (int)((g_sdram_ctrl[1] & 0x100U) >> 8);
}

/* reallocate SDRAM init table array and copy count 8-byte pairs. */
void sdram_set_init_table(const unsigned int *ctx, unsigned int count, const void *src)
{
    if (g_sdram_init_table[0] != 0u) {
        DMC_Deallocate_Memory((void *)(g_sdram_init_table[0]));
        g_sdram_init_table[0] = 0u;
    }
    g_sdram_init_table[1] = 0u;
    if (count != 0u) {
        unsigned int bytes = count << 3;
        DMC_Allocate_Memory(
            ctx[5], &g_sdram_init_table[0], bytes, 0u);
        if (g_sdram_init_table[0] != 0u) {
            g_sdram_init_table[1] = count;
            memcpy((void *)g_sdram_init_table[0], src, bytes);
        }
    }
}

/* replay SDRAM init pairs from g_sdram_init_table and poll reg4 bit 8. */
void sdram_replay_init_table(int mode)
{
    unsigned int count = g_sdram_init_table[1];
    unsigned int i = 0;

    if (!count || !g_sdram_init_table[0])
        return;
    if (sdram_get_reg4_bit8(0))
        return;
    do {
        unsigned int *pair = (unsigned int *)g_sdram_init_table[0];
        volatile unsigned int *reg = (volatile unsigned int *)*pair;
        g_sdram_init_table[0] += 4u;
        {
            unsigned int val = *(unsigned int *)g_sdram_init_table[0];
            g_sdram_init_table[0] += 4u;
            *reg = val;
        }
        i++;
    } while (i != count);
    *(volatile unsigned int *)0x90120004u = mode ? 1u : 0x01000000u;
    poll_until_timeout(sdram_get_reg4_bit8, 0, 0x147u);
}

/* SDRAM init driver ioctl dispatch (1, 7, 100..101, 1001..1005). */
void sdram_drv_ioctl(const unsigned int *drv, unsigned int *req)
{
    unsigned int cmd = req[0];
    const unsigned int *ctx = (const unsigned int *)drv[7];

    req[2] = 0u;
    switch ((int)cmd) {
    case 1u:
        g_sdram_init_table[1] = 0u;
        if (g_sdram_init_table[0]) {
            DMC_Deallocate_Memory((void *)(g_sdram_init_table[0]));
            g_sdram_init_table[0] = 0u;
        }
        break;
    case 7u:
        if (g_sdram_init_table[0]) {
            DMC_Deallocate_Memory((void *)(g_sdram_init_table[0]));
            g_sdram_init_table[0] = 0u;
        }
        break;
    case 100u:
    case 101u:
        break;
    case 1001u:
        sdram_set_init_table(ctx, req[3], (const void *)req[4]);
        break;
    case 1002u:
        req[3] = g_sdram_init_table[1];
        break;
    case 1003u:
        if (g_sdram_init_table[0] && req[4])
            memcpy((void *)req[4], (const void *)g_sdram_init_table[0], g_sdram_init_table[1] << 3);
        else
            req[2] = (unsigned int)-15;
        break;
    case 1004u:
        sdram_replay_init_table(req[3]);
        break;
    case 1005u:
        req[3] = sdram_total_size();
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}

void *drv_get_handle_22(void)
{
    if (!g_drv_h_22)
        g_drv_h_22 = drv_open(22, -1);
    return g_drv_h_22;
}

int drv_ioctl_22(struct DrvReq *req)
{
    void *h = drv_get_handle_22();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

unsigned int drv22_get_u32_3ed(void)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    return drv_ioctl_22(&req) != 0 ? 0u : req.arg0;
}

unsigned int drv22_get_3ed_shl20(void)
{
    return drv22_get_u32_3ed() << 20;
}

void drv22_set_u32_3ec(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.arg0 = val;
    drv_ioctl_22(&req);
}

void drv22_set_arg1_3eb(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EBu;
    req.arg1 = val;
    drv_ioctl_22(&req);
}

unsigned int drv22_get_u32_3ea(void)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    return drv_ioctl_22(&req) != 0 ? 0u : req.arg0;
}

void drv22_set_pair_3e9(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x3E9u;
    req.arg0 = a;
    req.arg1 = b;
    drv_ioctl_22(&req);
}

unsigned int model_init(void)
{
    if (is_model_cx2())
        return sdram_total_size();
    return 0;
}
