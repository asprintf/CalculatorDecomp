/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Client wrappers for the NAND driver (8): reads and writes that skip bad blocks. */

#include "nand_client.h"
#include "drv.h"
#include "libc.h"
#include "nand_parts.h"
#include "nucleus/nucleus.h"

extern unsigned int g_drv8_info_initialized;
extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);

/* verify `count` consecutive blocks pass warn_121cc/warn_12248 checks. */
int nand_check_erase_blocks(unsigned int addr, unsigned int count)
{
    while (count != 0u) {
        if (addr == drv_align_down_12564(addr) && warn_121cc(addr) != 0) {
            addr += drv_get_total_size();
            continue;
        }
        if (warn_12248(addr) != 0)
            return 0;
        count--;
        addr += drv_get_total_size();
    }
    return 1;
}

/* read across NAND blocks skipping bad blocks with progress callback. */
int nand_read_skip_bad(unsigned char *dst, int len, unsigned int addr,
                 unsigned int pct_start, unsigned char pct_end,
                 void (*progress_cb)(unsigned short))
{
    unsigned int n_blks = drv_get_info_18();
    unsigned int end = drv_get_total_size() * n_blks - 1u;
    unsigned int acc = 0u;
    int rem = len;
    unsigned int cur = addr;

    while (rem > 0 && cur < end) {
        unsigned int blk = drv_align_down_12564(cur);
        if (cur == blk && warn_121cc(blk) != 0) {
            cur += drv_get_total_size();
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
    while (len != 0u && addr < drv24_get_u32_3e9(13u)) {
        unsigned int blk = drv_align_down_12564(addr);
        if (addr == blk && warn_121cc(blk) != 0) {
            addr += drv_get_total_size();
        } else {
            int n = nand_write_units(addr, buf, len);
            if (n > 0) {
                buf += n;
                len -= (unsigned int)n;
                addr += (unsigned int)n;
                drv_get_total_size();
            }
        }
    }
    return len == 0u;
}

/* forget the cached handle of driver 8. */
void drv_clear_handle_8(void)
{
    g_drv_h_8 = 0;
}

void *drv_get_handle_8(void)
{
    if (!g_drv_h_8)
        g_drv_h_8 = drv_open(8, -1);
    return g_drv_h_8;
}

unsigned char drv8_get_u8_3f5(void)
{
    struct DrvReq req;
    req.cmd = 0x3F5u;
    req.arg0 = 0;
    drv_ioctl(drv_get_handle_8(), &req);
    return (unsigned char)req.arg0;
}

int drv8_cmd_3f4(unsigned int arg)
{
    struct DrvReq req;
    req.cmd = 0x3F4u;
    req.arg0 = arg;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

int drv8_cmd_3f0(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short *a4)
{
    struct DrvReq req;
    struct {
        unsigned int pad0;
        unsigned int f04;
        unsigned int pad1;
        unsigned int f0c;
        unsigned int f10;
        unsigned int pad2;
        unsigned short f18;
    } p;

    req.cmd = 0x3F0u;
    p.f04 = a2;
    p.f0c = a3;
    req.arg1 = (unsigned int)&p;
    p.f10 = a1;
    p.f18 = *a4;
    drv_ioctl(drv_get_handle_8(), &req);
    *a4 = p.f18;
    return req.status;
}

/* drv8 ioctl 0x3F3 with 3-word buffer, returning status and *out. */
int drv8_cmd_3f3(unsigned int a, unsigned int b, unsigned int *out)
{
    struct DrvReq req;
    unsigned int buf[3];
    req.cmd = 0x3F3u;
    buf[0] = a;
    buf[1] = b;
    req.arg1 = (unsigned int)buf;
    drv_ioctl(drv_get_handle_8(), &req);
    *out = buf[2];
    return req.status;
}

unsigned int drv8_cmd_3ef(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    unsigned int pair[3];
    pair[0] = a;
    pair[1] = b;
    req.cmd = 0x3EFu;
    req.arg1 = (unsigned int)pair;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.arg0;
}

/* drv8 ioctl 0x3EE with 3-word stack arg. */
int drv8_cmd_3ee(unsigned int a, unsigned int b, unsigned int c)
{
    struct DrvReq req;
    unsigned int args[3];
    args[0] = a;
    args[1] = b;
    args[2] = c;
    req.cmd = 0x3EEu;
    req.arg1 = (unsigned int)args;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

int drv8_cmd_3ed(unsigned int a, unsigned int b)
{
    struct DrvReq req;
    unsigned int pair[3];
    pair[0] = a;
    pair[1] = b;
    req.cmd = 0x3EDu;
    req.arg1 = (unsigned int)pair;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

int drv8_cmd_3f2(unsigned int a0, unsigned int a1, unsigned int a2, unsigned char a3, unsigned short *p)
{
    struct DrvReq req;
    unsigned int args[6];

    req.cmd = 0x3F2u;
    req.arg1 = (unsigned int)args;
    args[4] = a2;
    args[1] = a1;
    args[2] = 0;
    args[0] = a0;
    ((unsigned char *)args)[20] = a3;
    ((unsigned short *)args)[11] = *p;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[11];
    return req.status;
}

int drv8_cmd_3f1(unsigned int a0, unsigned int a1, unsigned int a2, unsigned char a3, unsigned short *p)
{
    struct DrvReq req;
    unsigned int args[6];

    req.cmd = 0x3F1u;
    req.arg1 = (unsigned int)args;
    args[4] = a2;
    args[1] = a1;
    args[2] = 0;
    args[0] = a0;
    ((unsigned char *)args)[20] = a3;
    ((unsigned short *)args)[11] = *p;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[11];
    return req.status;
}

int drv8_cmd_3ec(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4)
{
    struct DrvReq req;
    struct {
        unsigned int f00;
        unsigned int f04;
        unsigned int f08;
        unsigned int pad0;
        unsigned int f10;
        unsigned char f14;
        unsigned char pad1;
        unsigned short f16;
    } p;

    req.cmd = 0x3ECu;
    p.f00 = a1;
    p.f08 = a3;
    p.f04 = a2;
    req.arg1 = (unsigned int)&p;
    p.f10 = 0;
    p.f14 = 0;
    p.f16 = a4;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

int drv8_cmd_3eb(unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4)
{
    struct DrvReq req;
    struct {
        unsigned int f00;
        unsigned int f04;
        unsigned int f08;
        unsigned int pad0;
        unsigned int f10;
        unsigned char f14;
        unsigned char pad1;
        unsigned short f16;
    } p;

    req.cmd = 0x3EBu;
    p.f00 = a1;
    p.f08 = a3;
    p.f04 = a2;
    req.arg1 = (unsigned int)&p;
    p.f10 = 0;
    p.f14 = 0;
    p.f16 = a4;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.status;
}

int drv8_cmd_3ea(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4, unsigned short *p, unsigned int a6)
{
    struct DrvReq req;
    unsigned int args[7];

    (void)a6;

    req.cmd = 0x3EAu;
    req.arg1 = (unsigned int)args;
    args[0] = a0;
    args[1] = a2;
    args[2] = a3;
    args[4] = a1;
    args[5] = a4;
    ((unsigned short *)args)[12] = *p;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[12];
    return req.status;
}

int drv8_cmd_3e9(unsigned int a0, unsigned int a1, unsigned int a2, unsigned int a3, unsigned short a4, unsigned short *p, unsigned int a6)
{
    struct DrvReq req;
    unsigned int args[7];

    (void)a6;

    req.cmd = 0x3E9u;
    req.arg1 = (unsigned int)args;
    args[0] = a0;
    args[1] = a2;
    args[2] = a3;
    args[4] = a1;
    args[5] = a4;
    ((unsigned short *)args)[12] = *p;
    drv_ioctl(drv_get_handle_8(), &req);
    *p = ((unsigned short *)args)[12];
    return req.status;
}

unsigned int drv8_get_u32_3f6(void)
{
    struct DrvReq req;
    req.cmd = 0x3F6u;
    drv_ioctl(drv_get_handle_8(), &req);
    return req.arg0;
}

/* lazily query drv8 cmd 0x3E8 into g_drv_info_8364. */
void drv8_init_info_3e8(void)
{
    struct DrvReq req;
    unsigned int buf[11];

    if (g_drv8_info_initialized)
        return;
    req.status = (int)0x80000001u;
    req.cmd = 0x3E8u;
    req.arg1 = (unsigned int)buf;
    drv_ioctl(drv_get_handle_8(), &req);
    if (req.status == 0) {
        memcpy(&g_drv_info_8364, buf, 44u);
        g_drv8_info_initialized = 1u;
    }
}

unsigned int drv_align_down_12540(unsigned int addr)
{
    drv8_init_info_3e8();
    return addr & (~0u << g_drv_info_8364.shift);
}

unsigned int drv_align_down_12564(unsigned int addr)
{
    drv8_init_info_3e8();
    return addr & -(g_drv_info_8364.mult << g_drv_info_8364.shift);
}

unsigned char drv_get_info_01(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.bytes_00[1];
}

unsigned char drv_get_info_00(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.bytes_00[0];
}

unsigned int drv_get_info_28(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.field_28;
}

unsigned int drv_get_info_18(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.count;
}

unsigned int drv_get_info_14(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.mult;
}

unsigned char drv_get_info_24(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.bytes_1c[8];
}

unsigned int drv_get_info_10(void)
{
    drv8_init_info_3e8();
    return g_drv_info_8364.field_10;
}

unsigned int drv_get_shift_size(void)
{
    drv8_init_info_3e8();
    return 1u << g_drv_info_8364.shift;
}

unsigned int drv_get_total_size(void)
{
    unsigned int m = drv_get_info_14();
    return m * drv_get_shift_size();
}

/* count shift-sized units from aligned addr to next block boundary. */
unsigned int drv_span_units(unsigned int addr)
{
    unsigned int base, end;
    drv8_init_info_3e8();
    base = drv_align_down_12540(addr);
    end = drv_align_down_12564(base + drv_get_total_size());
    return (end - base) / drv_get_shift_size();
}

/* drop the cached driver 8 info so the next query reads it again. */
void drv8_reset_info(void)
{
    g_drv8_info_initialized = 0u;
    memset(&g_drv_info_8364, 0, 44u);
}

int warn_121cc(unsigned int arg) { return drv8_cmd_3ef(0x20524157u, arg); }

int nand_raw_cmd_3ee(unsigned int a, unsigned int b) { return drv8_cmd_3ee(0x20524157u, a, b); }

int warn_12248(unsigned int arg) { return drv8_cmd_3ed(0x20524157u, arg); }

int nand_raw_cmd_3ec(unsigned int a, unsigned int b, unsigned short c) { return drv8_cmd_3ec(0x20524157u, a, b, c); }

int nand_raw_cmd_3eb(unsigned int a, unsigned int b, unsigned short c) { return drv8_cmd_3eb(0x20524157u, a, b, c); }

/* write NAND units, padding partial single-unit writes with 0xFF. */
int nand_write_units(unsigned int addr, const void *src, unsigned int len)
{
    void *tmp = 0;
    unsigned int aligned = drv_align_down_12540(addr);
    const void *wbuf;
    unsigned short count;
    int rc;

    if (len < drv_get_shift_size()) {
        unsigned int pool = *(unsigned int *)((unsigned char *)drv_get_handle_8() + 20);
        if (DMC_Allocate_Memory(pool, &tmp, drv_get_shift_size(), 0u) != 0) {
            len = (unsigned int)-1;
            goto out;
        }
        wbuf = tmp;
        memset((void *)wbuf, 0xFF, drv_get_shift_size());
        memcpy((void *)wbuf, src, len);
        count = 1u;
    } else {
        unsigned int unit = drv_get_shift_size();
        count = (unsigned short)__aeabi_uidiv(len, unit);
        if (count > drv_span_units(aligned))
            count = (unsigned short)drv_span_units(aligned);
        wbuf = src;
        len = count * drv_get_shift_size();
    }
    rc = drv8_cmd_3ea(0x20524157u, aligned, (unsigned int)wbuf, 0u, 0u, &count, 1u);
    if (tmp)
        DMC_Deallocate_Memory((void *)(tmp));
    if (rc != 0)
        len = (unsigned int)-1;
out:
    return (int)len;
}

/* read NAND units, buffering unaligned or sub-unit reads. */
int nand_read_units(unsigned int addr, void *dst, unsigned int len)
{
    void *tmp = 0;
    unsigned int rbuf;
    unsigned short count;
    unsigned short off;
    int rc;

    off = (unsigned short)(addr % drv_get_shift_size());
    if (off != 0u || len < drv_get_shift_size()) {
        unsigned int pool = *(unsigned int *)((unsigned char *)drv_get_handle_8() + 20);
        if (DMC_Allocate_Memory(pool, &tmp, drv_get_shift_size(), 0u) != 0) {
            len = (unsigned int)-1;
            goto out;
        }
        count = 1u;
        rbuf = (unsigned int)tmp;
        if (off + len >= drv_get_shift_size())
            len = drv_get_shift_size() - off;
    } else {
        unsigned int unit = drv_get_shift_size();
        count = (unsigned short)__aeabi_uidiv(len, unit);
        if (count > drv_span_units(addr))
            count = (unsigned short)drv_span_units(addr);
        rbuf = (unsigned int)dst;
        len = count * drv_get_shift_size();
    }
    rc = drv8_cmd_3e9(0x20524157u, addr, rbuf, 0u, 0u, &count, 1u);
    if (tmp) {
        memcpy(dst, (const unsigned char *)tmp + off, len);
        DMC_Deallocate_Memory((void *)(tmp));
    }
    if (rc != 0)
        len = (unsigned int)-1;
out:
    return (int)len;
}

/* scan block from addr for first erased page (*buf == ~0U). */
int nand_find_erased_page(unsigned int addr)
{
    unsigned int start = drv_align_down_12564(addr);
    unsigned int end = start + drv_get_total_size();
    unsigned int *buf = (unsigned int *)pool_alloc_or_fallback(2048);

    if (buf) {
        while (addr < end) {
            unsigned int step = drv_get_shift_size();
            if (nand_read_units(addr, buf, step) == 0)
                break;
            if (*buf == 0xFFFFFFFFu) {
                dmc_free_if_in_pool(buf);
                goto out;
            }
            addr += drv_get_shift_size();
        }
        dmc_free_if_in_pool(buf);
    }
    addr = (unsigned int)-1;
out:
    return (int)addr;
}

/* compute offset using nand_find_erased_page or fallback total_size + arg. */
unsigned int drv_calc_offset_13540(unsigned int arg)
{
    int r = nand_find_erased_page(arg);
    if (r == -1)
        return (drv_get_total_size() + arg) - drv_get_shift_size();
    return (unsigned int)r - drv_get_shift_size();
}
