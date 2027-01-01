/* CFLAGS: -Os -fno-strict-aliasing -fno-inline */
/* Flash Partition Manager driver (24): partition map, wear statistics, client wrappers. */

#include "nand_parts.h"
#include "drv.h"
#include "nand_client.h"

extern unsigned int g_nand_stats[];
extern unsigned int g_nand_map[];

/* return NAND stats array entry idx. */
unsigned int nand_stats_get(unsigned int idx)
{
    return g_nand_stats[idx];
}

/* return NAND map array entry idx. */
unsigned int nand_map_get(unsigned int idx)
{
    return g_nand_map[idx];
}

/* store val into NAND map array entry idx. */
void nand_map_set(unsigned int idx, unsigned int val)
{
    g_nand_map[idx] = val;
}

/* latch g_nand_stats[14] into g_nand_stats[13]. */
void nand_stats_latch(void)
{
    g_nand_stats[13] = g_nand_stats[14];
}

unsigned int nand_map_scaled(int idx)
{
    return g_nand_map[idx] * drv_get_total_size();
}

void nand_stats_add_scaled(int map_idx, int stat_idx)
{
    unsigned int prev = nand_stats_get(map_idx);
    g_nand_stats[stat_idx] = nand_map_scaled(map_idx) + prev;
}

void nand_stats_update_13(void)
{
    g_nand_stats[14] = g_nand_stats[13];
    g_nand_stats[13] = drv_get_info_18() * drv_get_total_size();
}

/* walk blocks skipping bad ones while accumulating skipped size in stats[idx2]. */
void nand_skip_bad_blocks_stat(int idx1, int idx2)
{
    unsigned int addr = g_nand_stats[idx1];
    unsigned int need = nand_map_get(idx1);
    unsigned int good = 0;

    while (good < need) {
        if (warn_121cc(addr) != 0)
            g_nand_stats[idx2] += drv_get_total_size();
        else
            good++;
        addr += drv_get_total_size();
    }
}

/* accumulate total size while warn_121cc returns non-zero. */
void nand_stats_accum(int idx)
{
    while (warn_121cc(g_nand_stats[idx]) != 0)
        g_nand_stats[idx] += drv_get_total_size();
}

void nand_stats_flush(int a, int b)
{
    nand_stats_add_scaled(a, b);
    nand_skip_bad_blocks_stat(a, b);
    nand_stats_accum(b);
}

/* flush NAND stats slots 0..12 and record remaining blocks in g_nand_map[13]. */
void nand_stats_flush_all(void)
{
    unsigned int info;
    unsigned int used;

    g_nand_stats[0] = 0;
    nand_stats_flush(0, 1);
    nand_stats_flush(1, 2);
    nand_stats_flush(2, 3);
    nand_stats_flush(3, 4);
    nand_stats_flush(4, 5);
    nand_stats_flush(5, 6);
    nand_stats_flush(6, 7);
    nand_stats_flush(7, 8);
    nand_stats_flush(8, 9);
    nand_stats_flush(9, 10);
    nand_stats_flush(10, 11);
    nand_stats_flush(11, 12);
    nand_stats_flush(12, 13);
    info = drv_get_info_18();
    used = nand_stats_get(13) / drv_get_total_size();
    g_nand_map[13] = info - used;
}

/* NAND stats/map ioctl dispatcher. */
void nand_stats_drv_ioctl(void *unused, unsigned int *req)
{
    int cmd = (int)req[0];

    (void)unused;
    req[2] = 0u;
    switch (cmd) {
    case 100:
    case 101:
    case 7:
        break;
    case 0x3E9:
        req[3] = nand_stats_get(((const unsigned char *)req)[12]);
        break;
    case 0x3EA:
        req[3] = nand_map_get(((const unsigned char *)req)[12]);
        break;
    case 0x3EB:
        req[3] = nand_map_scaled(((const unsigned char *)req)[12]);
        break;
    case 0x3EC:
    case 1:
        nand_stats_flush_all();
        break;
    case 0x3ED:
        nand_map_set(((const unsigned char *)req)[12], req[7]);
        break;
    case 0x3EE:
        nand_stats_update_13();
        break;
    case 0x3EF:
        nand_stats_latch();
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}

/* forget the cached handle of driver 24. */
void drv_clear_handle_24(void)
{
    g_drv_h_24 = 0;
}

void *drv_get_handle_24(void)
{
    if (!g_drv_h_24)
        g_drv_h_24 = drv_open(24, -1);
    return g_drv_h_24;
}

void drv24_cmd_3ef(void)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EFu;
        drv_ioctl(h, &req);
    }
}

void drv24_cmd_3ee(void)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EEu;
        drv_ioctl(h, &req);
    }
}

/* drv24 ioctl 0x3ED with arg0/arg3. */
void drv24_cmd_3ed(unsigned int a, unsigned int b)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EDu;
        req.arg0 = a;
        req.arg3 = b;
        drv_ioctl(h, &req);
    }
}

void drv24_cmd_3ec(void)
{
    void *h = drv_get_handle_24();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3ECu;
        drv_ioctl(h, &req);
    }
}

/* drv24 ioctl 0x3EA returning u32 result. */
unsigned int drv24_get_u32_3ea(unsigned int arg)
{
    void *h = drv_get_handle_24();
    if (!h)
        return 0;
    {
        struct DrvReq req;
        req.cmd = 0x3EAu;
        req.arg0 = arg;
        drv_ioctl(h, &req);
        return req.arg0;
    }
}

/* drv24 ioctl 0x3EB returning u32 result. */
unsigned int drv24_get_u32_3eb(unsigned int arg)
{
    void *h = drv_get_handle_24();
    if (!h)
        return 0;
    {
        struct DrvReq req;
        req.cmd = 0x3EBu;
        req.arg0 = arg;
        drv_ioctl(h, &req);
        return req.arg0;
    }
}

/* drv24 ioctl 0x3E9 returning u32 result. */
unsigned int drv24_get_u32_3e9(unsigned int arg)
{
    void *h = drv_get_handle_24();
    if (!h)
        return 0;
    {
        struct DrvReq req;
        req.cmd = 0x3E9u;
        req.arg0 = arg;
        drv_ioctl(h, &req);
        return req.arg0;
    }
}
