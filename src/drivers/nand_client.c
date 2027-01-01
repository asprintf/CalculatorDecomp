/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Client wrappers for the NAND driver (8): reads and writes that skip bad blocks. */

#include "startup.h"
#include "nand_client.h"
#include "nand.h"
#include "drv.h"
#include "libc.h"
#include "nand_parts.h"
#include "nucleus/nucleus.h"

extern unsigned int g_nand_info_loaded;

/* erase count good blocks from addr on, skipping bad ones. */
int nand_erase_good_blocks(unsigned int addr, unsigned int count)
{
    while (count != 0u) {
        if (addr == nand_block_align_down(addr) && nand_raw_is_bad_block(addr) != 0) {
            addr += nand_get_block_size();
            continue;
        }
        if (nand_raw_erase_block(addr) != 0)
            return 0;
        count--;
        addr += nand_get_block_size();
    }
    return 1;
}

/* read across NAND blocks skipping bad blocks with progress callback. */
int nand_read_skip_bad(unsigned char *dst, int len, unsigned int addr,
                 unsigned int pct_start, unsigned char pct_end,
                 void (*progress_cb)(unsigned short))
{
    unsigned int n_blks = nand_get_block_count();
    unsigned int end = nand_get_block_size() * n_blks - 1u;
    unsigned int acc = 0u;
    int rem = len;
    unsigned int cur = addr;

    while (rem > 0 && cur < end) {
        unsigned int blk = nand_block_align_down(cur);
        if (cur == blk && nand_raw_is_bad_block(blk) != 0) {
            cur += nand_get_block_size();
        } else {
            int n = nand_read_units(cur, dst, (unsigned int)rem);
            if (n <= 0)
                return 0;
            rem -= n;
            dst += n;
            cur += (unsigned int)n;
            if (progress_cb) {
                acc += (unsigned int)n;
                if (acc >= 0x8000u) {
                    unsigned short p = (unsigned int)(len - rem) * (pct_end - pct_start) / (unsigned int)len;
                    acc = 0u;
                    progress_cb((unsigned short)(p + pct_start));
                }
            }
        }
    }
    if (rem != 0)
        return 0;
    if (progress_cb)
        progress_cb((unsigned short)pct_end);
    return 1;
}

/* write buffer across NAND blocks skipping bad blocks. */
int nand_write_skip_bad(const unsigned char *buf, unsigned int len, unsigned int addr)
{
    while (len != 0u && addr < nand_part_cmd_get_start(13u)) {
        unsigned int blk = nand_block_align_down(addr);
        if (addr == blk && nand_raw_is_bad_block(blk) != 0) {
            addr += nand_get_block_size();
        } else {
            int n = nand_write_units(addr, buf, len);
            if (n > 0) {
                buf += n;
                len -= (unsigned int)n;
                addr += (unsigned int)n;
                nand_get_block_size();
            }
        }
    }
    return len == 0u;
}

/* forget the cached driver handle. */
void nand_clear_handle(void)
{
    g_nand_handle = 0;
}

void *nand_get_handle(void)
{
    if (!g_nand_handle)
        g_nand_handle = drv_open(8, -1);
    return g_nand_handle;
}

unsigned char nand_cmd_get_io_mode(void)
{
    struct DrvReq req;
    req.cmd = 0x3F5u;
    req.arg0 = 0;
    drv_ioctl(nand_get_handle(), &req);
    return (unsigned char)req.arg0;
}

int nand_cmd_set_io_mode(unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    req.arg0 = arg;
    drv_ioctl(nand_get_handle(), &req);
    return req.status;
}

int nand_cmd_read_pages_raw(unsigned int addr, unsigned char *data, unsigned char *spare, unsigned short *count)
{
    struct DrvReq req;
    struct NandPageReq page;

    req.cmd = 0x3F0u;
    page.data = data;
    page.spare = spare;
    req.arg1 = (unsigned int)&page;
    page.addr = addr;
    page.count = *count;
    drv_ioctl(nand_get_handle(), &req);
    *count = page.count;
    return req.status;
}

/* classify the state byte in the spare area of the page at addr (see nand_get_oob_wear_state). */
int nand_cmd_get_wear_state(unsigned int tag, unsigned int addr, unsigned int *out)
{
    struct DrvReq req;
    struct NandBlockReq block;

    req.cmd = 0x3F3u;
    block.tag = tag;
    block.addr = addr;
    req.arg1 = (unsigned int)&block;
    drv_ioctl(nand_get_handle(), &req);
    *out = block.value;
    return req.status;
}

unsigned int nand_cmd_is_bad_block(unsigned int tag, unsigned int addr)
{
    struct DrvReq req;
    struct NandBlockReq block;

    block.tag = tag;
    block.addr = addr;
    req.cmd = 0x3EFu;
    req.arg1 = (unsigned int)&block;
    drv_ioctl(nand_get_handle(), &req);
    return req.arg0;
}

/* erase count blocks from addr on. */
int nand_cmd_erase_blocks(unsigned int tag, unsigned int addr, unsigned int count)
{
    struct DrvReq req;
    struct NandBlockReq block;

    block.tag = tag;
    block.addr = addr;
    block.value = count;
    req.cmd = 0x3EEu;
    req.arg1 = (unsigned int)&block;
    drv_ioctl(nand_get_handle(), &req);
    return req.status;
}

int nand_cmd_erase_block(unsigned int tag, unsigned int addr)
{
    struct DrvReq req;
    struct NandBlockReq block;

    block.tag = tag;
    block.addr = addr;
    req.cmd = 0x3EDu;
    req.arg1 = (unsigned int)&block;
    drv_ioctl(nand_get_handle(), &req);
    return req.status;
}

int nand_cmd_write_spare_user(unsigned int tag, unsigned int addr, unsigned char *user, unsigned char user_len,
                              unsigned short *count)
{
    struct DrvReq req;
    struct NandSpareReq spare;

    req.cmd = 0x3F2u;
    req.arg1 = (unsigned int)&spare;
    spare.user = user;
    spare.addr = addr;
    spare.spare = 0;
    spare.tag = tag;
    spare.user_len = user_len;
    spare.count = *count;
    drv_ioctl(nand_get_handle(), &req);
    *count = spare.count;
    return req.status;
}

int nand_cmd_read_spare_user(unsigned int tag, unsigned int addr, unsigned char *user, unsigned char user_len,
                              unsigned short *count)
{
    struct DrvReq req;
    struct NandSpareReq spare;

    req.cmd = 0x3F1u;
    req.arg1 = (unsigned int)&spare;
    spare.user = user;
    spare.addr = addr;
    spare.spare = 0;
    spare.tag = tag;
    spare.user_len = user_len;
    spare.count = *count;
    drv_ioctl(nand_get_handle(), &req);
    *count = spare.count;
    return req.status;
}

int nand_cmd_write_spare(unsigned int tag, unsigned int addr, unsigned char *buf, unsigned short count)
{
    struct DrvReq req;
    struct NandSpareReq spare;

    req.cmd = 0x3ECu;
    spare.tag = tag;
    spare.spare = buf;
    spare.addr = addr;
    req.arg1 = (unsigned int)&spare;
    spare.user = 0;
    spare.user_len = 0;
    spare.count = count;
    drv_ioctl(nand_get_handle(), &req);
    return req.status;
}

int nand_cmd_read_spare(unsigned int tag, unsigned int addr, unsigned char *buf, unsigned short count)
{
    struct DrvReq req;
    struct NandSpareReq spare;

    req.cmd = 0x3EBu;
    spare.tag = tag;
    spare.spare = buf;
    spare.addr = addr;
    req.arg1 = (unsigned int)&spare;
    spare.user = 0;
    spare.user_len = 0;
    spare.count = count;
    drv_ioctl(nand_get_handle(), &req);
    return req.status;
}

int nand_cmd_write_pages(unsigned int tag, unsigned int addr, unsigned char *data, unsigned char *user,
                         unsigned short user_len, unsigned short *count, unsigned int unused)
{
    struct DrvReq req;
    struct NandPageReq page;

    (void)unused;
    req.cmd = 0x3EAu;
    req.arg1 = (unsigned int)&page;
    page.tag = tag;
    page.data = data;
    page.user = user;
    page.addr = addr;
    page.user_len = user_len;
    page.count = *count;
    drv_ioctl(nand_get_handle(), &req);
    *count = page.count;
    return req.status;
}

int nand_cmd_read_pages(unsigned int tag, unsigned int addr, unsigned char *data, unsigned char *user,
                         unsigned short user_len, unsigned short *count, unsigned int unused)
{
    struct DrvReq req;
    struct NandPageReq page;

    (void)unused;
    req.cmd = 0x3E9u;
    req.arg1 = (unsigned int)&page;
    page.tag = tag;
    page.data = data;
    page.user = user;
    page.addr = addr;
    page.user_len = user_len;
    page.count = *count;
    drv_ioctl(nand_get_handle(), &req);
    *count = page.count;
    return req.status;
}

unsigned int nand_cmd_print_bad_blocks(void)
{
    struct DrvReq req;
    req.cmd = 0x3F6u;
    drv_ioctl(nand_get_handle(), &req);
    return req.arg0;
}

/* read the chip geometry from the driver the first time it is needed. */
void nand_load_info(void)
{
    struct DrvReq req;
    unsigned int buf[11];

    if (g_nand_info_loaded)
        return;
    req.status = (int)0x80000001u;
    req.cmd = 0x3E8u;
    req.arg1 = (unsigned int)buf;
    drv_ioctl(nand_get_handle(), &req);
    if (req.status == 0) {
        memcpy(&g_nand_info, buf, 44u);
        g_nand_info_loaded = 1u;
    }
}

unsigned int nand_page_align_down(unsigned int addr)
{
    nand_load_info();
    return addr & (~0u << g_nand_info.page_shift);
}

unsigned int nand_block_align_down(unsigned int addr)
{
    nand_load_info();
    return addr & -(g_nand_info.pages_per_block << g_nand_info.page_shift);
}

unsigned char nand_get_info_byte1(void)
{
    nand_load_info();
    return g_nand_info.bytes_00[1];
}

unsigned char nand_get_info_byte0(void)
{
    nand_load_info();
    return g_nand_info.bytes_00[0];
}

unsigned int nand_get_name(void)
{
    nand_load_info();
    return (unsigned int)g_nand_info.name;
}

unsigned int nand_get_block_count(void)
{
    nand_load_info();
    return g_nand_info.block_count;
}

unsigned int nand_get_pages_per_block(void)
{
    nand_load_info();
    return g_nand_info.pages_per_block;
}

unsigned char nand_get_user_spare_size(void)
{
    nand_load_info();
    return g_nand_info.bytes_1c[8];
}

unsigned int nand_get_spare_size(void)
{
    nand_load_info();
    return g_nand_info.spare_size;
}

unsigned int nand_get_page_size(void)
{
    nand_load_info();
    return 1u << g_nand_info.page_shift;
}

unsigned int nand_get_block_size(void)
{
    unsigned int m = nand_get_pages_per_block();
    return m * nand_get_page_size();
}

/* number of pages from addr to the end of its block. */
unsigned int nand_pages_to_block_end(unsigned int addr)
{
    unsigned int base, end;
    nand_load_info();
    base = nand_page_align_down(addr);
    end = nand_block_align_down(base + nand_get_block_size());
    return (end - base) / nand_get_page_size();
}

/* drop the cached geometry so the next query reads it again. */
void nand_reset_info(void)
{
    g_nand_info_loaded = 0u;
    memset(&g_nand_info, 0, 44u);
}

int nand_raw_is_bad_block(unsigned int arg) { return nand_cmd_is_bad_block(0x20524157u, arg); }

int nand_raw_erase_blocks(unsigned int a, unsigned int b) { return nand_cmd_erase_blocks(0x20524157u, a, b); }

int nand_raw_erase_block(unsigned int arg) { return nand_cmd_erase_block(0x20524157u, arg); }

int nand_raw_write_spare(unsigned int a, unsigned int b, unsigned short c) { return nand_cmd_write_spare(0x20524157u, a, b, c); }

int nand_raw_read_spare(unsigned int a, unsigned int b, unsigned short c) { return nand_cmd_read_spare(0x20524157u, a, b, c); }

/* write whole pages up to the end of the block; less than a page is padded with 0xFF. */
int nand_write_units(unsigned int addr, const void *src, unsigned int len)
{
    void *tmp = 0;
    unsigned int aligned = nand_page_align_down(addr);
    const void *wbuf;
    unsigned short count;
    int rc;

    if (len < nand_get_page_size()) {
        unsigned int pool = *(unsigned int *)((unsigned char *)nand_get_handle() + 20);
        if (DMC_Allocate_Memory(pool, &tmp, nand_get_page_size(), 0u) != 0) {
            len = (unsigned int)-1;
            goto out;
        }
        wbuf = tmp;
        memset((void *)wbuf, 0xFF, nand_get_page_size());
        memcpy((void *)wbuf, src, len);
        count = 1u;
    } else {
        unsigned int unit = nand_get_page_size();
        count = (unsigned short)__aeabi_uidiv(len, unit);
        if (count > nand_pages_to_block_end(aligned))
            count = (unsigned short)nand_pages_to_block_end(aligned);
        wbuf = src;
        len = count * nand_get_page_size();
    }
    rc = nand_cmd_write_pages(0x20524157u, aligned, wbuf, 0u, 0u, &count, 1u);
    if (tmp)
        DMC_Deallocate_Memory((void *)(tmp));
    if (rc != 0)
        len = (unsigned int)-1;
out:
    return (int)len;
}

/* read up to the end of the block; unaligned or short reads go through a one-page buffer. */
int nand_read_units(unsigned int addr, void *dst, unsigned int len)
{
    void *tmp = 0;
    unsigned int rbuf;
    unsigned short count;
    unsigned short off;
    int rc;

    off = (unsigned short)(addr % nand_get_page_size());
    if (off != 0u || len < nand_get_page_size()) {
        unsigned int pool = *(unsigned int *)((unsigned char *)nand_get_handle() + 20);
        if (DMC_Allocate_Memory(pool, &tmp, nand_get_page_size(), 0u) != 0) {
            len = (unsigned int)-1;
            goto out;
        }
        count = 1u;
        rbuf = (unsigned int)tmp;
        if (off + len >= nand_get_page_size())
            len = nand_get_page_size() - off;
    } else {
        unsigned int unit = nand_get_page_size();
        count = (unsigned short)__aeabi_uidiv(len, unit);
        if (count > nand_pages_to_block_end(addr))
            count = (unsigned short)nand_pages_to_block_end(addr);
        rbuf = (unsigned int)dst;
        len = count * nand_get_page_size();
    }
    rc = nand_cmd_read_pages(0x20524157u, addr, rbuf, 0u, 0u, &count, 1u);
    if (tmp) {
        memcpy(dst, (const unsigned char *)tmp + off, len);
        DMC_Deallocate_Memory((void *)(tmp));
    }
    if (rc != 0)
        len = (unsigned int)-1;
out:
    return (int)len;
}

/* address of the first erased page from addr to the end of its block, or -1. */
int nand_find_erased_page(unsigned int addr)
{
    unsigned int start = nand_block_align_down(addr);
    unsigned int end = start + nand_get_block_size();
    unsigned int *buf = (unsigned int *)pool_alloc_or_fallback(2048);

    if (buf) {
        while (addr < end) {
            unsigned int step = nand_get_page_size();
            if (nand_read_units(addr, buf, step) == 0)
                break;
            if (*buf == 0xFFFFFFFFu) {
                dmc_free_if_in_pool(buf);
                goto out;
            }
            addr += nand_get_page_size();
        }
        dmc_free_if_in_pool(buf);
    }
    addr = (unsigned int)-1;
out:
    return (int)addr;
}

/* address of the page before the first erased one, or the last page of a full block. */
unsigned int nand_find_last_written_page(unsigned int arg)
{
    int r = nand_find_erased_page(arg);
    if (r == -1)
        return (nand_get_block_size() + arg) - nand_get_page_size();
    return (unsigned int)r - nand_get_page_size();
}
