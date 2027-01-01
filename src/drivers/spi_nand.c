/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Serial NAND chip access: page and spare transfers, ECC status, bad blocks, erase. */

#include "spi_nand.h"
#include "console.h"
#include "libc.h"
#include "nand_client.h"
#include "nand_geom.h"
#include "nucleus/nucleus.h"
#include "serial_flash_client.h"

extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);

/* fill in the serial flash controller command (struct SfcCmd) for a NAND opcode. */
void spi_nand_build_cmd(struct SpiDesc *desc, unsigned char op, unsigned int arg0, unsigned int arg2)
{
    volatile unsigned char *d = (volatile unsigned char *)desc;

    memset(desc, 0, 20u);
    d[16] = 0;
    d[17] = 1;
    d[19] = op;
    d[6] = 1;
    d[12] = 0;
    d[15] = 0;
    switch (op) {
    case 0x10:
    case 0x13:
    case 0xD8:
        d[4] = 3;
        *(volatile unsigned int *)d = arg0;
        /* fall through */
    case 0x04:
    case 0x06:
    case 0xFF:
        d[12] = 1;
        break;
    case 0x1F:
        *(volatile unsigned int *)(d + 8) = arg2;
        *(volatile unsigned int *)d = arg0;
        d[12] = 1;
        d[4] = 1;
        break;
    case 0x0F:
        d[14] = 1;
        *(volatile unsigned int *)d = arg0;
        d[4] = 1;
        d[13] = 1;
        break;
    case 0x32:
    case 0x34:
        d[16] = 2;
        /* fall through */
    case 0x02:
    case 0x84:
        d[12] = 1;
        *(volatile unsigned int *)(d + 8) = arg2;
        d[4] = 2;
        *(volatile unsigned int *)d = arg0;
        break;
    case 0x6B:
        d[16] = 2;
        /* fall through */
    case 0x0B:
        d[5] = 8;
        *(volatile unsigned int *)(d + 8) = arg2;
        d[4] = 2;
        *(volatile unsigned int *)d = arg0;
        break;
    default:
        break;
    }
}

unsigned int nand_page_number(unsigned int n)
{
    return n / nand_geom_page_size();
}

/* read SPI NAND feature reg 0xC0 and decode status bits [6:4]. */
unsigned int spi_nand_read_status_ecc(void)
{
    static const unsigned int tbl[3] = { 0u, 0u, 0xFFFFFFFFu };
    struct SpiDesc desc;
    unsigned char st;

    spi_nand_build_cmd(&desc, 15u, 0xC0u, 0u);
    if (sfc_cmd_read_flash_status(desc, &st, 100u) == 0) {
        unsigned int bits = (st & 0x70u) >> 4;
        if (bits <= 2u)
            return tbl[bits];
    }
    return 0x80000001u;
}

/* check SPI NAND block-lock feature reg 0xA0 and clear if set. */
int spi_nand_unlock_blocks(void)
{
    struct SpiDesc desc;
    unsigned char st = 0u;

    spi_nand_build_cmd(&desc, 15u, 0xA0u, 0u);
    sfc_cmd_read_flash_status(desc, &st, 100u);
    if ((st & 0x7Cu) == 0u)
        return (int)0x80000001u;
    spi_nand_build_cmd(&desc, 31u, 0xA0u, 1u);
    st = 0u;
    return sfc_cmd_write_data(desc, &st, 1u, 100u);
}

unsigned int nand_plane_select(unsigned int n)
{
    return (__aeabi_uidiv(n, nand_geom_block_size()) & 1u) ? 0x1000u : 0u;
}

/* poll SPI NAND status register 0xC0 until OIP bit clears or timeout. */
int spi_nand_wait_ready(unsigned int timeout)
{
    unsigned int start = TMT_Retrieve_Clock();
    struct SpiDesc desc;
    unsigned char st;
    int err;

    spi_nand_build_cmd(&desc, 15u, 0xC0u, 0u);
    do {
        if (sfc_cmd_read_flash_status(desc, &st, 100u) != 0) {
            err = -5;
            break;
        }
        if ((TMT_Retrieve_Clock() - start) > timeout) {
            err = -50;
            break;
        }
        err = st & 1u;
    } while (err != 0);
    sfc_cmd_read_flash_status(desc, &st, 100u);
    return (st & 1u) ? err : 0;
}

/* program 128-byte NAND spare area and check status reg 0xC0. */
int spi_nand_write_spare_page(unsigned int addr, unsigned char *buf, int quad, unsigned int tag)
{
    unsigned int col = nand_geom_page_size();
    unsigned int op = !quad ? 0x02u : 0x32u;
    struct SpiDesc desc;
    unsigned char st;
    int rc;

    if (tag == 0x20464658u)
        buf[55] = 15u;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 6u, 0u, 0u);
    rc = sfc_cmd_start(desc, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, (unsigned char)op, nand_plane_select(addr) | col, 128u);
    rc = sfc_cmd_write_data(desc, buf, 128u, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 16u, nand_page_number(addr), 0u);
    rc = sfc_cmd_start(desc, 100u);
    if (rc != 0)
        goto out;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 15u, 0xC0u, 0u);
    if (sfc_cmd_read_flash_status(desc, &st, 100u) == 0 && (st & 8u))
        rc = (int)0x80000002u;
out:
    return rc;
}

/* program spare data across consecutive NAND pages. */
int nand_write_spare_pages(unsigned char *req, unsigned int flags)
{
    unsigned char *spare = *(unsigned char **)(req + 8);
    unsigned int addr;
    unsigned int count;
    unsigned int opt;
    unsigned char tmp[128];
    unsigned int i;
    int rc;

    addr = *(unsigned int *)(req + 4);
    count = *(unsigned short *)(req + 22);
    opt = *(unsigned int *)(req + 16);
    if (!spare) {
        spare = tmp;
        memset(tmp, 0xFF, 128u);
    }
    if (opt == 0u)
        req[20] = 0u;
    addr = nand_geom_page_align_down(addr);
    i = 0u;
    rc = -51;
    for (; i < count; i++, addr += nand_geom_page_size()) {
        rc = spi_nand_write_spare_page(addr, spare, (int)flags, *(unsigned int *)req);
        if (rc != 0)
            break;
        if (spare != tmp)
            spare += nand_geom_spare_size();
        else
            memset(spare, 0xFF, 128u);
    }
    *(unsigned short *)(req + 22) = (unsigned short)i;
    return rc;
}

/* SPI NAND page read (load page into cache, wait, read bytes). */
int spi_nand_read_page_bytes(unsigned int addr, void *buf, unsigned int col, unsigned int len, int quad)
{
    unsigned char op = !quad ? 11u : 107u;
    struct SpiDesc desc;
    int rc;

    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 19u, nand_page_number(addr), 0u);
    rc = sfc_cmd_start(desc, 100u);
    if (rc != 0)
        goto out;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, op, nand_plane_select(addr) | col, len);
    rc = sfc_cmd_read_data(desc, buf, len, 100u);
out:
    return rc;
}

/* read d bytes of the spare area of page a, from offset c. */
int spi_nand_read_spare_bytes(unsigned int a, unsigned int b, unsigned short c, unsigned int d, unsigned int e)
{
    unsigned int pg = nand_geom_page_size();
    unsigned short c2 = (unsigned short)(c + pg);
    return spi_nand_read_page_bytes(a, b, c2, d, e);
}

/* inspect NAND OOB status byte at offset 55 and classify wear/state. */
int nand_get_oob_wear_state(unsigned int unused, unsigned int addr, unsigned int *out, unsigned int arg3)
{
    unsigned char b;
    unsigned int aligned = nand_geom_page_align_down(addr);
    int rc;

    (void)unused;
    rc = spi_nand_read_spare_bytes(aligned, &b, 55u, 1u, arg3);
    if (rc == 0) {
        unsigned int d = b ^ 0x0Fu;
        if (b == 0x0Fu || (d & (0u - d)) == d) {
            *out = 2;
        } else {
            d = (~b) & 0xFFu;
            if (b == 0xFFu || (d & (0u - d)) == d)
                *out = 4;
            else
                *out = 0;
        }
    } else {
        *out = 0;
    }
    return rc;
}

/* read full NAND page + spare area via spi_nand_read_page_bytes. */
int spi_nand_read_full_page(unsigned int addr, void *buf, int quad)
{
    unsigned int total = (unsigned short)(nand_geom_page_size() + nand_geom_spare_size());

    return spi_nand_read_page_bytes(addr, buf, 0u, total, quad) == 0 ? 1 : 0;
}

/* read 100 bytes from SPI NAND OTP page 1 with reg 0xB0 save/restore. */
int spi_nand_read_otp_page1(void *buf)
{
    struct SpiDesc desc;
    unsigned char val;
    unsigned char saved;
    int rc;

    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 15u, 0xB0u, 0u);
    rc = sfc_cmd_read_flash_status(desc, &saved, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 0x1Fu, 0xB0u, 1u);
    val = 0x40u;
    rc = sfc_cmd_write_data(desc, &val, 1u, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 19u, 1u, 0u);
    if (sfc_cmd_start(desc, 100u) == 0 && spi_nand_wait_ready(100u) == 0) {
        spi_nand_build_cmd(&desc, 11u, 0u, 100u);
        sfc_cmd_read_data(desc, buf, 100u, 100u);
    }
    spi_nand_build_cmd(&desc, 0x1Fu, 0xB0u, 1u);
    val = saved;
    rc = sfc_cmd_write_data(desc, &val, 1u, 100u);
out:
    return rc;
}

/* write NAND page and OOB area with retries and status check. */
int spi_nand_program_page(unsigned int addr, unsigned int data, unsigned char *oob, unsigned int magic, int mode)
{
    struct SpiDesc desc;
    unsigned char st;
    unsigned int page_size = nand_geom_page_size();
    unsigned int cmd_main;
    unsigned int cmd_oob;
    int rc;
    int retries;

    if (mode == 0) {
        cmd_main = 2u;
        cmd_oob = 132u;
    } else {
        cmd_main = 50u;
        cmd_oob = 52u;
    }
    if (magic == 0x20464658u)
        oob[55] = 15u;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 6u, 0u, 0u);
    rc = sfc_cmd_start(desc, 100u);
    if (rc != 0)
        goto out;
    retries = 5;
    do {
        unsigned int col = nand_plane_select(addr);

        spi_nand_build_cmd(&desc, (unsigned char)cmd_main, col, page_size);
        rc = sfc_cmd_write_data(desc, (const void *)data, page_size, 100u);
        retries--;
        if (rc == 0) {
            if (retries != 4)
                log_if_enabled(nand_get_handle(), "Write Load: 0x%x Success!\r\n", addr);
            break;
        }
        log_if_enabled(nand_get_handle(), "Write Load: 0x%x Error: %d\r\n", addr, rc);
    } while (retries != 0);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, (unsigned char)cmd_oob, nand_plane_select(addr) | page_size, 128u);
    rc = sfc_cmd_write_data(desc, oob, 128u, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 16u, nand_page_number(addr), 0u);
    rc = sfc_cmd_start(desc, 100u);
    if (rc != 0)
        goto out;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 15u, 192u, 0u);
    if (sfc_cmd_read_flash_status(desc, &st, 100u) == 0 && (st & 8u))
        rc = (int)0x80000002u;
out:
    return rc;
}

/* read full NAND page + spare and verify ECC status reg 0xC0. */
int spi_nand_read_page_ecc(unsigned int addr, void *buf, unsigned int unused, int quad)
{
    unsigned int total = (unsigned short)(nand_geom_page_size() + nand_geom_spare_size());
    int rc;

    (void)unused;
    rc = spi_nand_read_page_bytes(addr, buf, 0u, total, quad);
    if (rc == 0) {
        rc = (int)spi_nand_read_status_ecc();
        if (rc != 0)
            log_if_enabled(nand_get_handle(), "Read status error at location: 0x%x Error: TI_ECC_UNCORRECTABLE\r\n", addr);
    } else {
        log_if_enabled(nand_get_handle(),
                             "Read status error at location: 0x%x Error: %d\r\n", addr, rc);
    }
    return rc == 0 ? 1 : 0;
}

/* read pages and optional spare data with up to 5 retries per page. */
int nand_read_pages_retry(unsigned int addr, unsigned char *data_out, unsigned char *spare_out,
                 unsigned short *count_io, unsigned int arg4)
{
    unsigned int psz = nand_geom_page_size();
    unsigned int ssz = nand_geom_spare_size();
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned char *h = (unsigned char *)nand_get_handle();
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
                    memcpy(data_out + i * nand_geom_page_size(), buf, nand_geom_page_size());
                if (spare_out)
                    memcpy(spare_out + i * nand_geom_spare_size(), buf + nand_geom_page_size(), nand_geom_spare_size());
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

/* scatter copy user bytes into NAND spare buffer layout. */
void nand_spare_scatter(unsigned char *spare, const unsigned char *src, unsigned int len, unsigned int flags)
{
    const unsigned char *p = src;
    (void)flags;
    unsigned char i;
    if (!p)
        return;
    if (nand_geom_spare_size() == 64u) {
        for (i = 0u; i < 4u; i++) {
            unsigned char n = (unsigned char)(len < 4u ? len : 4u);
            memcpy(spare + 4 + i * 16, p, n);
            p += n;
            len -= n;
        }
    } else {
        unsigned char n = (unsigned char)(len <= nand_geom_user_spare_size() ? len : nand_geom_user_spare_size());
        memcpy(spare + 32, p, n);
    }
}

/* write pages with optional spare data via spi_nand_program_page. */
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
            log_if_enabled(nand_get_handle(),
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

/* gather copy NAND spare buffer layout into user buffer. */
void nand_spare_gather(const unsigned char *spare, unsigned char *dst, unsigned int len, unsigned int flags)
{
    unsigned char *p = dst;
    (void)flags;
    unsigned char i;
    if (!p)
        return;
    if (nand_geom_spare_size() == 64u) {
        for (i = 0u; i < 4u; i++) {
            unsigned char n = (unsigned char)(len < 4u ? len : 4u);
            memcpy(p, spare + 4 + i * 16, n);
            p += n;
            len -= n;
        }
    } else {
        unsigned char n = (unsigned char)(len <= nand_geom_user_spare_size() ? len : nand_geom_user_spare_size());
        memcpy(p, spare + 32, n);
    }
}

/* read NAND spare bytes for `count` pages and gather via nand_spare_gather. */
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
        rc = spi_nand_read_spare_bytes(addr, spare, 0u, (unsigned char)nand_geom_spare_size(), arg1);
        if (rc != 0)
            break;
        {
            unsigned char n = ((const unsigned char *)req)[20];
            nand_spare_gather(spare, dst + i * n, n, req[0]);
        }
        if (spare != tmp)
            spare += nand_geom_spare_size();
        addr += nand_geom_page_size();
        i++;
    }
    *(unsigned short *)((unsigned char *)req + 22) = (unsigned short)i;
    return rc;
}

/* read pages and extract spare data with up to 5 retries per page. */
int nand_read_pages_spare_retry(unsigned int flags, unsigned int addr, unsigned char *data_out,
                 unsigned char *spare_out, unsigned int spare_stride,
                 unsigned short *count_io, unsigned int arg6)
{
    unsigned int psz = nand_geom_page_size();
    unsigned int ssz = nand_geom_spare_size();
    unsigned int cur = nand_geom_page_align_down(addr);
    unsigned char *h = (unsigned char *)nand_get_handle();
    unsigned char *buf;
    unsigned short i;
    int ok = 0;
    unsigned int n_read = 0u;

    if (!spare_out)
        spare_stride = 0u;
    if (DMC_Allocate_Memory(*(unsigned int *)(h + 20), &buf, psz + ssz, 0u) != 0)
        return 0;
    for (i = 0u; i < *count_io; i++) {
        int tries;
        for (tries = 0; tries < 5; tries++) {
            ok = spi_nand_read_page_ecc(cur, buf, flags, (int)arg6) != 0;
            if (ok) {
                memcpy(data_out + i * nand_geom_page_size(), buf, nand_geom_page_size());
                nand_spare_gather(buf + nand_geom_page_size(), spare_out + i * spare_stride, spare_stride, flags);
                cur += nand_geom_page_size();
                n_read++;
                break;
            }
        }
        if (!ok)
            break;
    }
    DMC_Deallocate_Memory((void *)(buf));
    *count_io = (unsigned short)n_read;
    return ok;
}

/* check NAND bad-block marker byte at page 0, page 1, and last page. */
int nand_is_bad_block(unsigned int unused, unsigned int addr, unsigned int arg2)
{
    unsigned int psz = (unsigned short)nand_geom_page_size();
    unsigned int blk = nand_geom_align_down_block(addr);
    unsigned char i;

    (void)unused;
    for (i = 0; i < 3; i++) {
        unsigned char b;
        unsigned int paddr;
        switch (i) {
        case 0:
            paddr = blk;
            break;
        case 1:
            paddr = blk + psz;
            break;
        default:
            paddr = blk + nand_geom_block_size() - psz;
            break;
        }
        if (spi_nand_read_spare_bytes(paddr, &b, 0u, 1u, arg2) != 0 || b != 0xFFu)
            return 1;
    }
    return 0;
}

unsigned int nand_print_bad_blocks(unsigned int arg)
{
    unsigned int i;
    unsigned int count;
    unsigned int ch;

    console_puts_if_enabled((unsigned int)nand_get_handle(), "\r\n");
    console_puts_if_enabled((unsigned int)nand_get_handle(), "-- Bad Block list --\r\n");
    i = 0u;
    count = 0u;
    while (i < nand_geom_block_count()) {
        if (nand_is_bad_block(0x20524157u, i * nand_geom_block_size(), arg) != 0) {
            ch = (unsigned int)nand_get_handle();
            count++;
            log_u32_hex(ch, i * nand_geom_block_size());
            console_puts_if_enabled((unsigned int)nand_get_handle(), "\r\n");
        }
        i++;
    }
    console_puts_if_enabled((unsigned int)nand_get_handle(), "-- Bad Block list end --\r\n");
    return count;
}

/* erase one NAND block (skipping bad-block check when tag == "XFF "). */
int nand_erase_block(unsigned int tag, unsigned int addr, unsigned int arg2)
{
    unsigned int blk = nand_geom_align_down_block(addr);
    struct SpiDesc desc;
    unsigned char st;
    int rc;

    if (tag != 0x20464658u && nand_is_bad_block(tag, blk, arg2) != 0)
        return 1;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 6u, 0u, 0u);
    rc = sfc_cmd_start(desc, 100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 0xD8u, nand_page_number(blk), 0u);
    rc = sfc_cmd_start(desc, 100u);
    if (rc != 0)
        goto out;
    rc = spi_nand_wait_ready(100u);
    if (rc != 0)
        goto out;
    spi_nand_build_cmd(&desc, 15u, 0xC0u, 0u);
    if (sfc_cmd_read_flash_status(desc, &st, 100u) == 0 && (st & 4u))
        rc = (int)0x80000003u;
out:
    return rc == 0 ? 1 : 0;
}

/* erase count blocks in a row. */
int nand_erase_blocks(unsigned int tag, unsigned int addr, unsigned int count, unsigned int arg3)
{
    unsigned int blk = nand_geom_align_down_block(addr);
    unsigned int i;

    for (i = 0u; i < count; i++) {
        if (!nand_erase_block(tag, blk, arg3))
            return 0;
        blk += nand_geom_block_size();
    }
    return 1;
}

/* issue SPI NAND reset command (0xFF), sleep 2 ticks, wait ready. */
int spi_nand_reset(void)
{
    struct SpiDesc desc;
    int rc;

    spi_nand_build_cmd(&desc, 0xFFu, 0u, 0u);
    rc = sfc_cmd_start(desc, 100u);
    TCC_Task_Sleep(2u);
    if (rc == 0) {
        rc = spi_nand_wait_ready(100u);
        if (rc == 0)
            return 0;
    }
    log_if_enabled(nand_get_handle(), "Reset Device failed! Status: 0x%x\r\n", rc);
    return rc;
}
