/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* Additional small leaf helpers: DMA HISR/IRQ, ASN.1, NCS locks, driver helpers. */

#include "drv.h"
#include "libc.h"
#include "nucleus/nucleus.h"

extern void *g_ncs_locks[10];
extern unsigned int g_ncs_fe40;

extern unsigned int vic_get_irq_bit(unsigned int idx);
extern void vic_enable_irq(unsigned int idx);
extern unsigned int drv_align_down_12540(unsigned int addr);
extern unsigned int drv_align_down_12564(unsigned int addr);
extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);
extern unsigned int div_ceil_4k(unsigned int n);
extern unsigned int nand_geom_page_size(void);
extern void keypad_wait_ready(void);
extern unsigned char keypad_total_pressed(void);
extern void spi_nand_read_page_bytes(unsigned int a, unsigned int b, unsigned short c, unsigned int d, unsigned int e);
extern unsigned int Dyn_Allocate(unsigned int a, unsigned int *out, unsigned int n, unsigned int z);
extern void Lisr_Register(unsigned int bit, unsigned int flag, unsigned int *out);
extern int serial_rx_read_byte_timeout(unsigned char *out, unsigned int flag);
extern int tlv_find_tag(const void *a, const void *b, unsigned int tag);
extern int tlv_read_uint(int r, unsigned int *out);
extern int nand_find_erased_page(void);
extern void *Ncs_Create_Ssl_Sem(unsigned int kind);
extern void sram_veneer_1fc40(void);
extern void sram_veneer_1fc68(void);
extern void drv8_init_info_3e8(void);

/* 0x00002A94: drv18 ioctl 0x3E9 with non-NULL ptr check. */
int drv18_cmd_3e9(unsigned int a, void *ptr)
{
    struct DrvReq req;
    if (!ptr)
        return -15;
    req.cmd = 0x3E9u;
    req.flags = 0;
    req.arg0 = a;
    req.arg1 = (unsigned int)ptr;
    return drv_ioctl_18(&req);
}

/* 0x00004B3C: call 0x4A6C with c offset by page_size. */
void nand_call_4a6c_page_off(unsigned int a, unsigned int b, unsigned short c, unsigned int d, unsigned int e)
{
    unsigned int pg = nand_geom_page_size();
    unsigned short c2 = (unsigned short)(c + pg);
    spi_nand_read_page_bytes(a, b, c2, d, e);
}

/* 0x00005CF4: drv24 ioctl 0x3ED with arg0/arg3. */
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

/* 0x0000654C: PMU mode dispatch. */
void pmu_mode_654c(unsigned char *obj, unsigned char mode)
{
    switch (mode) {
    case 12:
        sram_veneer_1fc40();
        break;
    case 13:
        sram_veneer_1fc68();
        break;
    case 0: case 1: case 2: case 3: case 4:
    case 5: case 6: case 7: case 8:
        obj[0x55] = mode;
        nu_sleep_task(10);
        break;
    }
}

/* 0x0000D518: wait until <= 4 keys pressed (up to 20 x 10 ms). */
void keypad_wait_release(void)
{
    unsigned int i = 0;

    keypad_wait_ready();
    while (keypad_total_pressed() > 4u && i < 20u) {
        i++;
        nu_sleep_task(10);
        keypad_wait_ready();
    }
}

/* 0x0000F510: poll 0xF43C up to 5120 times until it returns 0. */
unsigned int poll_f43c_5120(void)
{
    unsigned char b;
    unsigned short i = 0;

    while (i < 5120u) {
        if (serial_rx_read_byte_timeout(&b, 0) == 0)
            break;
        i++;
    }
    return i;
}

/* 0x00010300: match ASN.1 tag 0x80A0 and decode into obj+0x44. */
int asn1_decode_80a0(const void *a, const void *b, unsigned char *obj)
{
    int r = tlv_find_tag(a, b, 0x80A0u);
    if (!r) {
        *(unsigned int *)(obj + 0x44) = 0xFFFFFFFFu;
        return 1;
    }
    return tlv_read_uint(r, (unsigned int *)(obj + 0x44)) != 0;
}

/* 0x00010F1C: convert ASCII hex char to nibble (0..15), returning 0 if invalid. */
unsigned char hex_char_to_nibble(int c)
{
    unsigned char u = (unsigned char)toupper(c);
    if (isdigit(u))
        return (unsigned char)(u - '0');
    if (isxdigit(u))
        return (unsigned char)(u - '7');
    return 0;
}

/* 0x00010F98: fill 4KB-page-count array slice at dst[pages*idx..] with val. */
void fill_64k_pages(unsigned int *dst, unsigned int idx, unsigned int val)
{
    unsigned int pages = div_ceil_4k(0x10000u);
    unsigned int *p = dst + pages * idx;
    while (pages != 0) {
        p++;
        p[-1] = val;
        pages--;
    }
}

/* 0x00012208: drv8 ioctl 0x3EE with 3-word stack arg. */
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

/* 0x00012670: count shift-sized units from aligned addr to next block boundary. */
unsigned int drv_span_units(unsigned int addr)
{
    unsigned int base, end;
    drv8_init_info_3e8();
    base = drv_align_down_12540(addr);
    end = drv_align_down_12564(base + drv_get_total_size());
    return (end - base) / drv_get_shift_size();
}

/* 0x00013540: compute offset using 0x134BC or fallback total_size + arg. */
unsigned int drv_calc_offset_13540(unsigned int arg)
{
    int r = nand_find_erased_page();
    if (r == -1)
        return (drv_get_total_size() + arg) - drv_get_shift_size();
    return (unsigned int)r - drv_get_shift_size();
}

/* 0x00016924: DMA HISR init — disable DMA INT, create HISR, register IRQ 3. */
void dma_hisr_create(void)
{
    volatile unsigned int *dma = (volatile unsigned int *)0xBC000000u;
    unsigned int dummy;
    dma[0x24 / 4] &= ~1u;
    nu_delete_obj_b478(g_dma_hisr_obj);
    Lisr_Register(vic_get_irq_bit(3u), 0, &dummy);
}

/* 0x000169E4: DMA IRQ dispatch — handle active channels 0..5, re-enable IRQ 3. */
extern void dma_ch_irq_handler(unsigned char ch);
void dma_irq_dispatch(void)
{
    volatile unsigned int *dma = (volatile unsigned int *)0xBC000000u;
    unsigned int status = dma[0];
    unsigned int ch;

    for (ch = 0; ch < 6; ch++) {
        unsigned int mask = 1u << ch;
        if (status & mask)
            dma_ch_irq_handler((unsigned char)ch);
    }
    vic_enable_irq(3u);
}

/* 0x00017AF0: allocate/query word via 0xA360, setting g_ncs_fe44 on failure. */
unsigned int ncs_crypto_malloc(unsigned int size)
{
    unsigned int out;
    if (Dyn_Allocate(g_ncs_fe40, &out, size, 0) != 0) {
        g_ncs_fe44 = 1u;
        out = 0;
    }
    return out;
}

/* 0x0001A128: get bit n from bitstring (returns 0 if out of range). */
int asn1_get_bit_1a128(unsigned int **bs, int bit)
{
    int word_idx;
    if (bit < 0)
        return 0;
    word_idx = bit >> 5;
    if ((int)bs[1] <= word_idx)
        return 0;
    return (int)((bs[0][word_idx] >> (bit & 31)) & 1u);
}

/* 0x0001A740: lazily allocate 10 lock handles in g_ncs_locks. */
void ncs_init_locks(void)
{
    unsigned int i;
    for (i = 0u; i < 10u; i++) {
        if (g_ncs_locks[i] == 0u)
            g_ncs_locks[i] = Ncs_Create_Ssl_Sem(1u);
    }
}

/* 0x0001A778: lock/unlock NCS mutex slot type (mode & 1 locks, else unlocks). */
void ncs_lock(int mode, int type)
{
    if (!g_ncs_locks[type])
        ncs_init_locks();
    if (mode & 1)
        nu_wrap_99fc(g_ncs_locks[type], -1);
    else
        nu_wrap_98b4(g_ncs_locks[type]);
}

extern void call_8264_flag(const char *s);
extern const char *boot_stage_banner(void);
extern char *boot_get_version_str(void);
extern const char *boot_print_banner(void);
extern const char *get_build_date_str(void);
extern int auth_is_dev_mode(void);
extern const char g_boot_100_msg[];

/* 0x0000FE58: print Boot ROM banner, version, build date, and key mode. */
void boot_print_banner_info(void)
{
    call_8264_flag("\n\n\n\r");
    call_8264_flag(boot_stage_banner());
    call_8264_flag("(");
    call_8264_flag(boot_get_version_str());
    call_8264_flag(")\r\n");
    call_8264_flag(boot_print_banner());
    call_8264_flag(g_boot_100_msg);
    call_8264_flag(get_build_date_str());
    call_8264_flag("\r\n\r\n");
    if (auth_is_dev_mode())
        call_8264_flag("Using developer keys.\r\n");
    else
        call_8264_flag("Using production keys.\r\n");
    call_8264_flag(g_boot_100_msg);
}

extern unsigned int bn_mul_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);
extern unsigned int bn_mul_add_words(unsigned int *rp, const unsigned int *ap, int num, unsigned int w);

/* 0x0001DC74: schoolbook multi-precision multiply (r = a[0..na-1] * b[0..nb-1]). */
void bn_mul_normal(unsigned int *r, const unsigned int *a, int na, const unsigned int *b, int nb)
{
    unsigned int *rr;

    if (na < nb) {
        int itmp = na;
        const unsigned int *ltmp = a;
        na = nb;
        a = b;
        nb = itmp;
        b = ltmp;
    }
    rr = &r[na];
    rr[0] = bn_mul_words(r, a, na, b[0]);
    for (;;) {
        if (--nb <= 0) return;
        rr[1] = bn_mul_add_words(&r[1], a, na, b[1]);
        if (--nb <= 0) return;
        rr[2] = bn_mul_add_words(&r[2], a, na, b[2]);
        if (--nb <= 0) return;
        rr[3] = bn_mul_add_words(&r[3], a, na, b[3]);
        if (--nb <= 0) return;
        rr[4] = bn_mul_add_words(&r[4], a, na, b[4]);
        rr += 4;
        r += 4;
        b += 4;
    }
}

/* 0x0001A7C4: locked integer increment via ncs_lock callback. */
int ncs_add_lock(int *ptr, int delta, int type)
{
    int ret;
    ncs_lock(9, type);
    *ptr += delta;
    ret = *ptr;
    ncs_lock(10, type);
    return ret;
}

/* 0x0000DEDC: seed PRNG from 64-bit hardware ID CRC32 + timer2 and return 32-bit random word. */
extern void drv17_get_info_3e8(unsigned int *a, unsigned int *b, unsigned char *c);
extern unsigned int crc32_update_byte(unsigned int crc, unsigned char b);
extern unsigned int crc32_finish(unsigned int crc);
extern unsigned int timer2_read_inv16_thunk(void);
extern void srand(unsigned int seed);
extern int rand(void);

unsigned int boot_seed_rand_chip_id(void)
{
    unsigned int a;
    unsigned int b;
    unsigned int crc;
    unsigned char c;

    drv17_get_info_3e8(&a, &b, &c);
    crc = 0x37A52D19u;
    crc = crc32_update_byte(crc, (unsigned char)(a & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 8) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 16) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((a >> 24) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)(b & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 8) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 16) & 0xFFu));
    crc = crc32_update_byte(crc, (unsigned char)((b >> 24) & 0xFFu));
    crc = crc32_finish(crc);
    srand(timer2_read_inv16_thunk() + crc);
    {
        unsigned int hi = (unsigned int)rand();
        hi <<= 16;
        hi |= (unsigned int)rand();
        return hi;
    }
}
