/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* NAND page/spare read-write helpers (0x00005050..0x00005480). */

#include "drv.h"
#include "libc.h"
#include "nand_geom.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"

/* 0x00005050: read pages and optional spare data with up to 5 retries per page. */
int nand_read_pages_retry(unsigned int addr, unsigned char *data_out, unsigned char *spare_out,
                 unsigned short *count_io, unsigned int arg4)
{
    unsigned int psz = nand_geom_page_size();
    unsigned int ssz = nand_geom_get_10();
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned char *h = (unsigned char *)drv_get_handle_8();
    unsigned char *buf;
    unsigned int i;
    int rc = -1;

    if (DMC_Allocate_Memory(*(unsigned int *)(h + 20), &buf, psz + ssz, 0u) != 0)
        return -1;
    for (i = 0u; i < *count_io; i++) {
        int tries = 0;
        int ok;
        do {
            ok = spi_nand_read_full_page(cur, buf, (int)arg4);
            if (ok) {
                if (data_out)
                    memcpy_thunk(data_out + i * nand_geom_page_size(), buf, nand_geom_page_size());
                if (spare_out)
                    memcpy_thunk(spare_out + i * nand_geom_get_10(), buf + nand_geom_page_size(), nand_geom_get_10());
                break;
            }
            tries++;
        } while (tries < 5);
        if (!ok) {
            rc = -1;
            break;
        }
        rc = 0;
        cur += nand_geom_page_size();
    }
    *count_io = (unsigned short)i;
    DMC_Deallocate_Memory((void *)(buf));
    return rc;
}

/* 0x0000517C: scatter copy user bytes into NAND spare buffer layout. */
void nand_spare_scatter(unsigned char *spare, const unsigned char *src, unsigned int len, unsigned int flags)
{
    const unsigned char *p = src;
    (void)flags;
    unsigned char i;
    if (!p)
        return;
    if (nand_geom_get_10() == 64u) {
        for (i = 0u; i < 4u; i++) {
            unsigned char n = (unsigned char)(len < 4u ? len : 4u);
            memcpy_thunk(spare + 4 + i * 16, p, n);
            p += n;
            len -= n;
        }
    } else {
        unsigned char n = (unsigned char)(len <= nand_geom_get_flag24() ? len : nand_geom_get_flag24());
        memcpy_thunk(spare + 32, p, n);
    }
}

/* 0x0000520C: write pages with optional spare data via spi_nand_program_page. */
int nand_write_pages_spare(unsigned int flags, unsigned int addr, const unsigned char *data,
                 const unsigned char *spare, unsigned int spare_stride,
                 unsigned short *count_io, unsigned int arg6)
{
    unsigned int cur = nand_geom_page_align_down(addr);
    int rc = (int)0x80000001u;
    int i = 0;
    unsigned char tmp[128];

    if (!spare)
        spare_stride = 0u;
    while (*count_io > (unsigned short)((i << 16) >> 16)) {
        memset(tmp, 0xFF, 128u);
        nand_spare_scatter(tmp, spare, spare_stride, flags);
        rc = spi_nand_program_page(cur, (unsigned int)data, tmp, flags, (int)arg6);
        if (rc != 0) {
            log_if_enabled_11974(drv_get_handle_8(),
                                 "Write status error at location: 0x%x Error: %d\r\n", cur, rc);
            break;
        }
        i++;
        spare += spare_stride;
        data += nand_geom_page_size();
        cur += nand_geom_page_size();
    }
    *count_io = i;
    return rc;
}

/* 0x00005310: gather copy NAND spare buffer layout into user buffer. */
void nand_spare_gather(const unsigned char *spare, unsigned char *dst, unsigned int len, unsigned int flags)
{
    unsigned char *p = dst;
    (void)flags;
    unsigned char i;
    if (!p)
        return;
    if (nand_geom_get_10() == 64u) {
        for (i = 0u; i < 4u; i++) {
            unsigned char n = (unsigned char)(len < 4u ? len : 4u);
            memcpy_thunk(p, spare + 4 + i * 16, n);
            p += n;
            len -= n;
        }
    } else {
        unsigned char n = (unsigned char)(len <= nand_geom_get_flag24() ? len : nand_geom_get_flag24());
        memcpy_thunk(p, spare + 32, n);
    }
}

/* 0x000053A0: read NAND spare bytes for `count` pages and gather via nand_spare_gather. */
int nand_read_spare_pages(unsigned int *req, unsigned int arg1)
{
    unsigned char tmp[128];
    unsigned int p = req[1];
    unsigned char *spare = (unsigned char *)req[2];
    unsigned char *dst = (unsigned char *)req[4];
    unsigned int addr;
    unsigned short count;
    unsigned int i;
    int rc;

    if (!spare)
        spare = tmp;
    if (!dst)
        ((unsigned char *)req)[20] = 0u;
    count = *(const unsigned short *)((const unsigned char *)req + 22);
    addr = nand_geom_page_align_down(p);
    i = 0u;
    rc = -51;
    while (i < count) {
        rc = nand_call_4a6c_page_off(addr, spare, 0u, (unsigned char)nand_geom_get_10(), arg1);
        if (rc != 0)
            break;
        {
            unsigned char n = ((const unsigned char *)req)[20];
            nand_spare_gather(spare, dst + i * n, n, req[0]);
        }
        if (spare != tmp)
            spare += nand_geom_get_10();
        addr += nand_geom_page_size();
        i++;
    }
    *(unsigned short *)((unsigned char *)req + 22) = (unsigned short)i;
    return rc;
}

/* 0x00005480: read pages and extract spare data with up to 5 retries per page. */
int nand_read_pages_spare_retry(unsigned int flags, unsigned int addr, unsigned char *data_out,
                 unsigned char *spare_out, unsigned int spare_stride,
                 unsigned short *count_io, unsigned int arg6)
{
    unsigned int psz = nand_geom_page_size();
    unsigned int ssz = nand_geom_get_10();
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned char *h = (unsigned char *)drv_get_handle_8();
    unsigned char *buf;
    unsigned int i;
    int ok = 0;

    if (!spare_out)
        spare_stride = 0u;
    if (DMC_Allocate_Memory(*(unsigned int *)(h + 20), &buf, psz + ssz, 0u) != 0)
        return 0;
    for (i = 0u; (unsigned short)i < *count_io; i++) {
        int tries = 0;
        do {
            ok = spi_nand_read_page_ecc(cur, buf, flags, (int)arg6);
            if (ok) {
                ok = 1;
                memcpy_thunk(data_out + (unsigned short)i * nand_geom_page_size(), buf, nand_geom_page_size());
                nand_spare_gather(buf + nand_geom_page_size(), spare_out + spare_stride * (unsigned short)i, spare_stride, flags);
                cur += nand_geom_page_size();
                break;
            }
            tries++;
        } while (tries < 5);
        if (!ok)
            break;
    }
    DMC_Deallocate_Memory((void *)(buf));
    *count_io = i;
    return ok;
}
