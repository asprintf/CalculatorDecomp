/* CFLAGS: -Os -fno-strict-aliasing */
/* NAND page/spare read-write helpers (0x00005050..0x00005480). */

extern volatile unsigned int __stack_chk_guard;
extern void __stack_chk_fail(void) __attribute__((noreturn));
extern void *memset(void *dst, int c, unsigned int n);
extern void *memcpy_thunk(void *dst, const void *src, unsigned int n);
extern unsigned int nand_geom_page_size(void);
extern unsigned int nand_geom_get_10(void);
extern unsigned int nand_geom_get_flag24(void);
extern unsigned int nand_geom_page_align_down(unsigned int addr);
extern void *drv_get_handle_8(void);
extern int Dyn_Allocate(unsigned int pool, unsigned char **out, unsigned int size, unsigned int suspend);
extern int Dyn_Deallocate(void *block);
extern int spi_nand_read_full_page(unsigned int addr, unsigned char *buf, int flag);
extern int spi_nand_read_page_ecc(unsigned int addr, unsigned char *buf, unsigned int flags, int arg3);
extern int spi_nand_program_page(unsigned int addr, unsigned int data, unsigned char *spare, unsigned int flags, int arg4);
extern int nand_call_4a6c_page_off(unsigned int addr, unsigned char *buf, unsigned int off, unsigned char len, unsigned int arg4);
extern void log_if_enabled_11974(void *drv, const char *fmt, ...);

/* 0x00005050: read pages and optional spare data with up to 5 retries per page. */
int nand_read_pages_retry(unsigned int addr, unsigned char *data_out, unsigned char *spare_out,
                 unsigned short *count_io, unsigned int arg4)
{
    unsigned int psz = nand_geom_page_size();
    unsigned int ssz = nand_geom_get_10();
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned char *h = (unsigned char *)drv_get_handle_8();
    unsigned char *buf = 0;
    unsigned int i;
    int rc = -1;

    if (Dyn_Allocate(*(unsigned int *)(h + 20), &buf, psz + ssz, 0u) != 0)
        return -1;
    for (i = 0u; i < *count_io; i++) {
        int tries;
        for (tries = 0; tries < 5; tries++) {
            if (spi_nand_read_full_page(cur, buf, (int)arg4))
                break;
        }
        if (tries == 5) {
            rc = -1;
            break;
        }
        if (data_out)
            memcpy_thunk(data_out + i * nand_geom_page_size(), buf, nand_geom_page_size());
        if (spare_out)
            memcpy_thunk(spare_out + i * nand_geom_get_10(), buf + nand_geom_page_size(), nand_geom_get_10());
        rc = 0;
        cur += nand_geom_page_size();
    }
    *count_io = (unsigned short)i;
    Dyn_Deallocate((void *)(buf));
    return rc;
}

/* 0x0000517C: scatter copy user bytes into NAND spare buffer layout. */
void nand_spare_scatter(unsigned char *spare, const unsigned char *src, unsigned int len)
{
    unsigned char i;
    if (!src)
        return;
    if (nand_geom_get_10() == 64u) {
        for (i = 0u; i < 4u; i++) {
            unsigned char n = (unsigned char)(len < 4u ? len : 4u);
            memcpy_thunk(spare + 4 + i * 16, src, n);
            src += n;
            len -= n;
        }
    } else {
        unsigned char n = (unsigned char)(len <= nand_geom_get_flag24() ? len : nand_geom_get_flag24());
        memcpy_thunk(spare + 32, src, n);
    }
}

/* 0x0000520C: write pages with optional spare data via spi_nand_program_page. */
int nand_write_pages_spare(unsigned int flags, unsigned int addr, const unsigned char *data,
                 const unsigned char *spare, unsigned int spare_stride,
                 unsigned short *count_io, unsigned int arg6)
{
    volatile unsigned int guard = __stack_chk_guard;
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned short i;
    int rc = (int)0x80000001u;
    unsigned char tmp[128];

    if (!spare)
        spare_stride = 0u;
    for (i = 0u; i < *count_io; i++) {
        memset(tmp, 0xFF, 128u);
        nand_spare_scatter(tmp, spare, spare_stride);
        rc = spi_nand_program_page(cur, (unsigned int)data, tmp, flags, (int)arg6);
        if (rc != 0) {
            log_if_enabled_11974(drv_get_handle_8(),
                                 "Write status error at location: 0x%x Error: %d\r\n", cur, rc);
            break;
        }
        spare += spare_stride;
        data += nand_geom_page_size();
        cur += nand_geom_page_size();
    }
    *count_io = i;
    if (guard != __stack_chk_guard)
        __stack_chk_fail();
    return rc;
}

/* 0x00005310: gather copy NAND spare buffer layout into user buffer. */
void nand_spare_gather(const unsigned char *spare, unsigned char *dst, unsigned int len)
{
    unsigned char i;
    if (!dst)
        return;
    if (nand_geom_get_10() == 64u) {
        for (i = 0u; i < 4u; i++) {
            unsigned char n = (unsigned char)(len < 4u ? len : 4u);
            memcpy_thunk(dst, spare + 4 + i * 16, n);
            dst += n;
            len -= n;
        }
    } else {
        unsigned char n = (unsigned char)(len <= nand_geom_get_flag24() ? len : nand_geom_get_flag24());
        memcpy_thunk(dst, spare + 32, n);
    }
}

/* 0x000053A0: read NAND spare bytes for `count` pages and gather via nand_spare_gather. */
int nand_read_spare_pages(unsigned int *req, unsigned int arg1)
{
    volatile unsigned int canary = __stack_chk_guard;
    unsigned char tmp[128];
    unsigned char *spare = (unsigned char *)req[2];
    unsigned int addr = nand_geom_page_align_down(req[1]);
    unsigned char *dst = (unsigned char *)req[4];
    unsigned short count = *(const unsigned short *)((const unsigned char *)req + 22);
    unsigned short i;
    int rc = -51;

    if (!spare)
        spare = tmp;
    if (!dst)
        ((unsigned char *)req)[20] = 0u;
    for (i = 0u; i < count; i++) {
        rc = nand_call_4a6c_page_off(addr, spare, 0u, (unsigned char)nand_geom_get_10(), arg1);
        if (rc != 0)
            break;
        {
            unsigned char n = ((const unsigned char *)req)[20];
            nand_spare_gather(spare, dst + i * n, n);
        }
        if (spare != tmp)
            spare += nand_geom_get_10();
        addr += nand_geom_page_size();
    }
    *(unsigned short *)((unsigned char *)req + 22) = i;
    if (canary != __stack_chk_guard)
        __stack_chk_fail();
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
    unsigned char *buf = 0;
    unsigned short i;
    int ok = 0;

    if (!spare_out)
        spare_stride = 0u;
    if (Dyn_Allocate(*(unsigned int *)(h + 20), &buf, psz + ssz, 0u) != 0)
        return 0;
    for (i = 0u; i < *count_io; i++) {
        int tries;
        ok = 0;
        for (tries = 0; tries < 5; tries++) {
            ok = spi_nand_read_page_ecc(cur, buf, flags, (int)arg6);
            if (ok)
                break;
        }
        if (!ok)
            break;
        memcpy_thunk(data_out + i * nand_geom_page_size(), buf, nand_geom_page_size());
        nand_spare_gather(buf + nand_geom_page_size(), spare_out + spare_stride * i, spare_stride);
        cur += nand_geom_page_size();
    }
    Dyn_Deallocate((void *)(buf));
    *count_io = i;
    return ok;
}
