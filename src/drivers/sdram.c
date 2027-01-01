/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* MEMC-FTDDR3030 driver (22): SDRAM controller setup and size. */

#include "sdram.h"
#include "drv.h"
#include "libc.h"
#include "model.h"
#include "nucleus/nucleus.h"
#include "timer.h"

/* Registers of the Faraday FTDDR3030 memory controller. */
struct SdramRegs {
    unsigned int config;            /* +0x00 */
    unsigned int state;             /* +0x04: SDRAM_STATE_* */
    unsigned int pad_08[2];
    unsigned int ranks;             /* +0x10: size code of each rank, and a bit that says whether rank 1 exists */
};

#define SDRAM ((volatile struct SdramRegs *)0x90120000u)

#define SDRAM_STATE_START    0x00000001u
#define SDRAM_STATE_INIT_OK  0x00000100u

extern unsigned int g_sdram_init_table[];
extern const unsigned int g_sdram_bank_sizes_mb[6];

unsigned int sdram_bank_size_mb(unsigned int idx)
{
    if (idx <= 5u)
        return g_sdram_bank_sizes_mb[idx];
    return 0;
}

/* size of both ranks in MB. */
unsigned int sdram_total_size(void)
{
    unsigned int reg = SDRAM->ranks;
    unsigned int sz = sdram_bank_size_mb(reg & 7u);
    if (reg & 0x10000u)
        sz += sdram_bank_size_mb((reg & 0x700u) >> 8);
    return sz;
}

/* return 1 once the SDRAM controller has finished initialising. */
int sdram_init_done(void *unused)
{
    (void)unused;
    return (int)((SDRAM->state & SDRAM_STATE_INIT_OK) >> 8);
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

/* write the address and value pairs of the init table, start the controller and wait for it. */
void sdram_replay_init_table(int mode)
{
    unsigned int count = g_sdram_init_table[1];
    unsigned int i = 0;

    if (!count || !g_sdram_init_table[0])
        return;
    if (sdram_init_done(0))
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
    SDRAM->state = mode ? SDRAM_STATE_START : 0x01000000u;
    poll_until_timeout(sdram_init_done, 0, 0x147u);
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

void *sdram_get_handle(void)
{
    if (!g_sdram_handle)
        g_sdram_handle = drv_open(22, -1);
    return g_sdram_handle;
}

int sdram_ioctl(struct DrvReq *req)
{
    void *h = sdram_get_handle();
    if (!h)
        return -6;
    drv_ioctl(h, req);
    return req->status;
}

unsigned int sdram_cmd_get_size_mb(void)
{
    struct DrvReq req;
    req.cmd = 0x3EDu;
    return sdram_ioctl(&req) != 0 ? 0u : req.arg0;
}

unsigned int sdram_cmd_get_size_bytes(void)
{
    return sdram_cmd_get_size_mb() << 20;
}

void sdram_cmd_init(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3ECu;
    req.arg0 = val;
    sdram_ioctl(&req);
}

void sdram_cmd_get_init_table(unsigned int val)
{
    struct DrvReq req;
    req.cmd = 0x3EBu;
    req.arg1 = val;
    sdram_ioctl(&req);
}

unsigned int sdram_cmd_get_init_count(void)
{
    struct DrvReq req;
    req.cmd = 0x3EAu;
    return sdram_ioctl(&req) != 0 ? 0u : req.arg0;
}

void sdram_cmd_set_init_table(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    req.cmd = 0x3E9u;
    req.arg0 = a;
    req.arg1 = b;
    sdram_ioctl(&req);
}

unsigned int sdram_size_mb_cx2(void)
{
    if (is_model_cx2())
        return sdram_total_size();
    return 0;
}
