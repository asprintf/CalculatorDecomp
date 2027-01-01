/* CFLAGS: -Os -fno-strict-aliasing -fno-inline */
/* Flash Partition Manager driver (24): where each partition starts and how many blocks it has, with client
   wrappers. */

#include "nand_parts.h"
#include "drv.h"
#include "nand_client.h"

extern unsigned int g_nand_part_start[];
extern unsigned int g_nand_part_blocks[];

/* start address of partition idx. */
unsigned int nand_part_get_start(unsigned int idx)
{
    return g_nand_part_start[idx];
}

/* size of partition idx in blocks. */
unsigned int nand_part_get_blocks(unsigned int idx)
{
    return g_nand_part_blocks[idx];
}

/* set the size of partition idx in blocks. */
void nand_part_set_blocks(unsigned int idx, unsigned int val)
{
    g_nand_part_blocks[idx] = val;
}

/* put back the write limit saved by nand_part_limit_to_chip. Entry 13 is the end of the last partition. */
void nand_part_restore_limit(void)
{
    g_nand_part_start[13] = g_nand_part_start[14];
}

unsigned int nand_part_get_size(int idx)
{
    return g_nand_part_blocks[idx] * nand_get_block_size();
}

void nand_part_set_next_start(int map_idx, int stat_idx)
{
    unsigned int prev = nand_part_get_start(map_idx);
    g_nand_part_start[stat_idx] = nand_part_get_size(map_idx) + prev;
}

void nand_part_limit_to_chip(void)
{
    g_nand_part_start[14] = g_nand_part_start[13];
    g_nand_part_start[13] = nand_get_block_count() * nand_get_block_size();
}

/* move the start of partition idx2 up by one block for each bad block in partition idx1. */
void nand_part_add_bad_blocks(int idx1, int idx2)
{
    unsigned int addr = g_nand_part_start[idx1];
    unsigned int need = nand_part_get_blocks(idx1);
    unsigned int good = 0;

    while (good < need) {
        if (nand_raw_is_bad_block(addr) != 0)
            g_nand_part_start[idx2] += nand_get_block_size();
        else
            good++;
        addr += nand_get_block_size();
    }
}

/* move the start of partition idx to the first good block. */
void nand_part_skip_bad_start(int idx)
{
    while (nand_raw_is_bad_block(g_nand_part_start[idx]) != 0)
        g_nand_part_start[idx] += nand_get_block_size();
}

void nand_part_locate_next(int a, int b)
{
    nand_part_set_next_start(a, b);
    nand_part_add_bad_blocks(a, b);
    nand_part_skip_bad_start(b);
}

/* work out where all partitions start, and how many blocks are left after the last one. */
void nand_part_locate_all(void)
{
    unsigned int info;
    unsigned int used;

    g_nand_part_start[0] = 0;
    nand_part_locate_next(0, 1);
    nand_part_locate_next(1, 2);
    nand_part_locate_next(2, 3);
    nand_part_locate_next(3, 4);
    nand_part_locate_next(4, 5);
    nand_part_locate_next(5, 6);
    nand_part_locate_next(6, 7);
    nand_part_locate_next(7, 8);
    nand_part_locate_next(8, 9);
    nand_part_locate_next(9, 10);
    nand_part_locate_next(10, 11);
    nand_part_locate_next(11, 12);
    nand_part_locate_next(12, 13);
    info = nand_get_block_count();
    used = nand_part_get_start(13) / nand_get_block_size();
    g_nand_part_blocks[13] = info - used;
}

/* commands of the partition manager. */
void nand_part_drv_ioctl(void *unused, unsigned int *req)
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
        req[3] = nand_part_get_start(((const unsigned char *)req)[12]);
        break;
    case 0x3EA:
        req[3] = nand_part_get_blocks(((const unsigned char *)req)[12]);
        break;
    case 0x3EB:
        req[3] = nand_part_get_size(((const unsigned char *)req)[12]);
        break;
    case 0x3EC:
    case 1:
        nand_part_locate_all();
        break;
    case 0x3ED:
        nand_part_set_blocks(((const unsigned char *)req)[12], req[7]);
        break;
    case 0x3EE:
        nand_part_limit_to_chip();
        break;
    case 0x3EF:
        nand_part_restore_limit();
        break;
    default:
        req[2] = (unsigned int)-6;
        break;
    }
}

/* forget the cached driver handle. */
void nand_part_clear_handle(void)
{
    g_nand_part_handle = 0;
}

void *nand_part_get_handle(void)
{
    if (!g_nand_part_handle)
        g_nand_part_handle = drv_open(24, -1);
    return g_nand_part_handle;
}

void nand_part_cmd_restore_limit(void)
{
    void *h = nand_part_get_handle();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EFu;
        drv_ioctl(h, &req);
    }
}

void nand_part_cmd_limit_to_chip(void)
{
    void *h = nand_part_get_handle();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EEu;
        drv_ioctl(h, &req);
    }
}

/* set the size of partition a to b blocks. */
void nand_part_cmd_set_blocks(unsigned int a, unsigned int b)
{
    void *h = nand_part_get_handle();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3EDu;
        req.arg0 = a;
        req.arg3 = b;
        drv_ioctl(h, &req);
    }
}

void nand_part_cmd_locate_all(void)
{
    void *h = nand_part_get_handle();
    if (h) {
        struct DrvReq req;
        req.cmd = 0x3ECu;
        drv_ioctl(h, &req);
    }
}

/* size of a partition in blocks. */
unsigned int nand_part_cmd_get_blocks(unsigned int arg)
{
    void *h = nand_part_get_handle();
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

/* size of a partition in bytes. */
unsigned int nand_part_cmd_get_size(unsigned int arg)
{
    void *h = nand_part_get_handle();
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

/* start address of a partition. */
unsigned int nand_part_cmd_get_start(unsigned int arg)
{
    void *h = nand_part_get_handle();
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
