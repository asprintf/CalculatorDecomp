/* CFLAGS: -Os -fno-strict-aliasing -fno-tree-dominator-opts */
/* Hardware helpers: UART, Fastboot RAM cache, Keypad, SDRAM bus test, PL190 VIC save/restore. */

#include "libc.h"
#include "nucleus/nucleus.h"

extern unsigned int g_var_8ba8;
extern unsigned int g_init_tbl_end;
extern unsigned char g_keypad_state[];
extern unsigned int g_keypad_ptr;
extern unsigned int g_uart_ctx_8360;
extern unsigned char g_flag_a402a72c;
extern unsigned int g_var_a70c;
extern void uart_save_regs(void *ctx);
extern int nu_cmp_counts_7f3c(void *p);
extern int drv7_cmd_3ed_check(unsigned char flag);
extern void drv7_cmd_3ec_read(unsigned char flag, void *p);
extern void drv7_cmd_3ea_write_str(unsigned char flag, void *p);
extern int thunk_89bc(void *ctx, const void *buf, unsigned int len);
extern void sub_00008A98(void *ctx);
extern int Sem_Delete(void *p);
extern unsigned int timer2_read_inv16(void);
extern int poll_until_timeout(int (*pred)(void *), void *arg, unsigned int timeout);
extern int serial_status_bit1(void *ctx);
extern int serial_status_bit0(void *ctx);
extern int serial_reg9_bit0(void *ctx);
extern unsigned int keypad_get_78(void);
extern int keypad_total_pressed(void);
extern int keypad_match_chord(const unsigned char *pairs);
extern unsigned int vic_get_irq_bit(int idx);
extern void vic_disable_irq(int idx);
extern void dma_hisr_create(void);
extern unsigned char g_keypad_hisr[];
extern unsigned char g_irq_slots_a738[];
extern int is_model_101(void);
extern void *drv_open(int cls, unsigned int idx);
extern int keypad_total_pressed(void);
extern int keypad_is_key_pressed(unsigned char row, unsigned char col);
extern void vic_enable_irq(int idx);
extern int memcmp(const void *a, const void *b, unsigned int n);
extern unsigned int g_mmu_l1_table[];
extern void cache_clean_inv_drain_b(void);
extern void mmu_tlb_inv_mva(unsigned int va);
extern int Hisr_Create(unsigned char *hisr, const char *name, unsigned int entry,
                        unsigned int prio, unsigned int stack_addr, unsigned int stack_size);
extern int Lisr_Register(int vec, unsigned int handler, unsigned int *old_out);
extern void vic_select_irq(int idx);
extern void keypad_hisr_handler(void);
extern void keypad_irq_activate(void);
extern unsigned int rtos_get_clock(void);
extern int sdram_data_bus_test(int mode);
extern int sdram_addr_bus_test(unsigned int set_bit);
extern int sdram_verify_pattern(unsigned int step_units);
extern unsigned int get_flag_a402a72c(void);
extern int drv7_get_config_32(unsigned int idx, void *dst);
extern int drv7_set_config_32(unsigned int idx, const void *src);
extern unsigned char call_8184_u8(void);
extern unsigned char call_81e0_u8(void);

struct UartCtx {
    volatile unsigned int *regs;
    unsigned int pad[5];
    int loopback;
};

struct UartStatus {
    unsigned int reg50;
    unsigned int b31;
    unsigned int b30;
    unsigned int b29;
    unsigned int b25;
    unsigned int b24;
    unsigned int byte1;
    unsigned int byte0;
};

/* 0x00008754 */
void uart_reset_stats_save(unsigned char *ctx)
{
    memset(ctx + 0x9C, 0, 16);
    uart_save_regs(ctx);
}

/* 0x00008778 */
void uart_unlock_8778(unsigned char *ctx)
{
    Sem_Delete(ctx + 8);
    uart_irq_disable(ctx);
}

/* 0x00008794 */
int uart_has_60(unsigned char *ctx)
{
    return nu_cmp_counts_7f3c(ctx + 0x60) == 0;
}

/* 0x000087AC */
int uart_has_44(unsigned char *ctx)
{
    return nu_cmp_counts_7f3c(ctx + 0x44) == 0;
}

/* 0x000087C4 */
int uart_not_has_44(unsigned char *ctx)
{
    return uart_has_44(ctx) == 0;
}

/* 0x000087F0 */
int uart_write_byte(void *ctx, unsigned char b)
{
    return thunk_89bc(ctx, &b, 1);
}

/* 0x0000880C */
int uart_write_str(void *ctx, const char *s)
{
    unsigned int len = strlen(s);
    return thunk_89bc(ctx, s, len);
}

/* 0x00008B20 */
void uart_set_loopback_en(struct UartCtx *ctx, int en)
{
    if (en == ctx->loopback)
        return;
    if (en)
        ctx->regs[0x10 / 4] |= 0x100000u;
    else
        ctx->regs[0x10 / 4] &= ~0x100000u;
    while (ctx->regs[0x10 / 4] & 0x100u)
        ;
    ctx->loopback = en;
}

/* 0x00008B98 */
void uart_read_status_regs(struct UartCtx *ctx, struct UartStatus *out)
{
    unsigned int v;

    out->reg50 = ctx->regs[0x50 / 4];
    v = ctx->regs[0x54 / 4];
    out->b31 = v >> 31;
    out->b29 = (v >> 29) & 1u;
    out->b24 = (v >> 24) & 1u;
    out->b30 = (v >> 30) & 1u;
    out->b25 = (v >> 25) & 1u;
    out->byte1 = (v >> 8) & 0xFFu;
    out->byte0 = v & 0xFFu;
}

/* 0x00008C2C */
void uart_trigger_reg10_bit8(struct UartCtx *ctx)
{
    ctx->regs[0x10 / 4] |= 0x100u;
    while (ctx->regs[0x10 / 4] & 0x100u)
        ;
}

/* 0x00008FA8 */
int uart_wait_tx_ready(void *ctx)
{
    return poll_until_timeout(serial_status_bit1, ctx, 0xA3u) ? 0 : -50;
}

/* 0x000090B8 */
int uart_wait_rx_ready(void *ctx)
{
    return poll_until_timeout(serial_status_bit0, ctx, 0xA3u) ? 0 : -50;
}

/* 0x00008184 */
int call_8138_flag(void)
{
    return drv7_cmd_3ed_check(g_flag_a402a72c);
}

/* 0x000081E0 */
void call_8194_flag(void *p)
{
    drv7_cmd_3ec_read(g_flag_a402a72c, p);
}

/* 0x000082C4 */
void call_8264_flag(void *p)
{
    drv7_cmd_3ea_write_str(g_flag_a402a72c, p);
}

/* 0x0000D4A8 */
void boot_set_delay_d4a8(int val)
{
    unsigned short *base = (unsigned short *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    base[7] = (unsigned short)(val + 1000);
}

/* 0x0000E348 */
void keypad_get_4e(void)
{
    keypad_match_chord(g_keypad_ptr + 0x4Eu);
}

/* 0x0000E35C */
void keypad_get_46(void)
{
    keypad_match_chord(g_keypad_ptr + 0x46u);
}

/* 0x0000E384 */
void keypad_get_56(void)
{
    keypad_match_chord(g_keypad_ptr + 0x56u);
}

/* 0x0000E48C */
void keypad_copy_state(void *dst)
{
    memcpy_thunk(dst, g_keypad_state, 18);
}

/* 0x0000E5B0 */
void keypad_irq_activate(void)
{
    vic_disable_irq(17);
    rtos_activate_hisr(g_keypad_hisr);
}

/* 0x0000E64C */
int keypad_wait_ready(void)
{
    poll_until_timeout((int (*)(void *))keypad_get_78, 0, 0x666u);
    return keypad_total_pressed() != 0;
}

/* 0x0000E698 */
void call_fn_ptr(void (*fn)(void))
{
    fn();
}

/* 0x0000EBE4: 16-bit walking-1 / walking-0 SDRAM data bus test at 0x10000000. */
int sdram_data_bus_test(int walk_ones)
{
    volatile unsigned short *p = (volatile unsigned short *)0x10000000u;
    unsigned int bit = 1;
    int i;

    for (i = 0; i < 16; i++) {
        unsigned short pat = walk_ones ? (unsigned short)bit : (unsigned short)(~bit);
        *p = pat;
        if (*p != pat)
            return 0;
        bit <<= 1;
    }
    return 1;
}

/* 0x0000EC40: compute SDRAM address-line test address. */
unsigned int sdram_addr_pattern(int bit, int set_bit)
{
    unsigned int off = set_bit ? (1u << bit) : ~(1u << bit);
    return 0x10000000u + (off & 0x00FFFFFEu);
}

/* 0x00011550: count 4-byte entries in init table [0xA4028BA8..0xA4028BDC). */
int get_init_table_count(void)
{
    return (int)(&g_init_tbl_end - &g_var_8ba8);
}

/* 0x0000960C: poll pred(arg) until nonzero or timer2-based timeout expires. */
int poll_until_timeout(int (*pred)(void *), void *arg, unsigned int timeout)
{
    unsigned int t0 = timer2_read_inv16();

    while (timeout > (unsigned short)(timer2_read_inv16() - t0)) {
        int r = pred(arg);
        if (r != 0)
            return r;
    }
    return pred(arg);
}

/* 0x00006FC8: copy sleep stub from 0x00023718, clean D-cache, drain WB, inv I-cache. */
unsigned int pmu_install_sleep_stub(void *dst, unsigned int unused, unsigned int len)
{
    unsigned int old;
    volatile unsigned int *veneer = (volatile unsigned int *)&g_init_tbl_end;

    (void)unused;
    memcpy_thunk(dst, (const void *)0x00023718u, len);
    old = rtos_control_interrupts(~0u);
    __asm__ volatile (
        "1: mrc p15, 0, r15, c7, c10, 3\n"
        "   bne 1b\n"
        "   mov r0, #0\n"
        "   mcr p15, 0, r0, c7, c10, 4\n"
        ::: "r0", "cc", "memory"
    );
    *veneer = *veneer;
    __asm__ volatile (
        "   mov r0, #0\n"
        "   mcr p15, 0, r0, c7, c5, 0\n"
        ::: "r0", "memory"
    );
    return rtos_control_interrupts(old);
}

/* 0x000083A0: mask matching IRQ slot and activate its HISR if armed. */
void uart_irq_dispatch(unsigned int irq_bit)
{
    int i;

    for (i = 0; i < 2; i++) {
        unsigned char *entry = g_irq_slots_a738 + 352 * i;
        unsigned int idx = entry[0];

        if (irq_bit == vic_get_irq_bit((int)idx)) {
            vic_disable_irq((int)idx);
            if (*(unsigned int *)(entry + 16) != 0)
                rtos_activate_hisr(entry + 4);
        }
    }
}

/* 0x00008D9C: wait for serial reg9 bit0 within ms timeout, then update regs[9]/regs[8]. */
int uart_wait_reg9_bit0(struct UartCtx *ctx, unsigned int ms)
{
    unsigned short timeout = (unsigned short)((ms << 15) / 1000u);

    if (poll_until_timeout(serial_reg9_bit0, ctx, timeout)) {
        ctx->regs[9] |= 1u;
        ctx->regs[8] &= ~2u;
        return 0;
    }
    return -50;
}

/* 0x0000EDC4: copy 514-byte SDRAM pattern across [0x10000000..0x11000000) with stride. */
unsigned int sdram_write_pattern(int stride_mult)
{
    unsigned int addr = 0x10000000u;
    unsigned int step = (unsigned int)(514 * stride_mult);
    unsigned int chunk = 514u;
    unsigned int rem = 0x01000000u;

    while (addr < 0x11000000u) {
        if (chunk > rem)
            chunk = rem;
        memcpy_thunk((void *)addr, (const void *)0x00021088u, chunk);
        rem -= chunk;
        addr += step;
    }
    return addr;
}

/* 0x00011D90: invoke active init-table callbacks, then create DMA HISR. */
void init_table_run_callbacks(void)
{
    void **tbl = (void **)get_var_8ba8_addr();
    int count = get_init_table_count();
    int i;

    for (i = 0; i < count; i++) {
        unsigned int *obj = (unsigned int *)tbl[i];
        if (obj[3] != 0)
            ((void (*)(void *))obj[1])(obj);
    }
    dma_hisr_create();
}

/* 0x00007FCC: lazily open and return driver class-7 handle for index 0 or 1. */
void *drv7_get_handle(unsigned int idx)
{
    void **handles = (void **)(&g_flag_a402a72c + 4);

    if (idx > 1u)
        return 0;
    if (!handles[idx])
        handles[idx] = drv_open(7, idx);
    return handles[idx];
}

/* 0x0000E2C8: check whether keypad matches exact chord of (row, col) pairs terminated by 0xFF. */
int keypad_match_chord(const unsigned char *pairs)
{
    unsigned int count = 0;
    unsigned int i;

    if (!keypad_total_pressed())
        return 0;
    for (i = 0; i < 4u; i++) {
        unsigned char row = pairs[i * 2u];
        if (row == 0xFFu)
            break;
        if (!keypad_is_key_pressed(row, pairs[i * 2u + 1u]))
            return 0;
        count++;
    }
    return keypad_total_pressed() == (int)count ? 1 : 0;
}

/* 0x0000E5CC: keypad IRQ handler — snapshot scan registers and re-enable IRQ 17. */
void keypad_hisr_handler(void)
{
    volatile unsigned int *kp = (volatile unsigned int *)0x900E0000u;

    if (kp[2] & 1u) {
        volatile unsigned short *regs = (volatile unsigned short *)0x900E0010u;
        unsigned short *dst = (unsigned short *)g_keypad_state;
        unsigned int i;

        rtos_protect(g_keypad_state + 0x18);
        for (i = 0; i < 9u; i++)
            dst[i] = regs[i];
        *(unsigned int *)(g_keypad_state + 0x78) = 1u;
        rtos_unprotect();
    }
    kp[2] = 7u;
    vic_enable_irq(17);
}

/* 0x0000EC8C: SDRAM address-line walking test across 16 MB power-of-two offsets. */
int sdram_addr_bus_test(unsigned int base)
{
    unsigned int bits = (unsigned int)bit_length_u32(0x01000000u);
    unsigned int i, j;

    for (i = 0; i < bits; i++)
        *(volatile unsigned short *)sdram_addr_pattern(i, base) = (unsigned short)i;
    for (i = 0; i < bits; i++) {
        *(volatile unsigned short *)sdram_addr_pattern(i, base) = 0xFFFFu;
        for (j = 0; j < bits; j++) {
            if (j != i && *(volatile unsigned short *)sdram_addr_pattern(j, base) != (unsigned short)j)
                return 0;
        }
        *(volatile unsigned short *)sdram_addr_pattern(i, base) = (unsigned short)i;
    }
    return 1;
}

/* 0x0000EE20: verify 0x10000000..0x11000000 against ROM pattern at 0x00021088. */
int sdram_verify_pattern(unsigned int step_units)
{
    unsigned int addr = 0x10000000u;
    unsigned int step = step_units * 514u;
    unsigned int chunk = 514u;
    unsigned int rem = 0x01000000u;

    while (addr < 0x11000000u) {
        if (chunk > rem)
            chunk = rem;
        if (memcmp((const void *)addr, (const void *)0x00021088u, chunk) != 0)
            return 0;
        rem -= chunk;
        addr += step;
    }
    return 1;
}

/* 0x00011344: replace MMU L1 section entry for va with clean/inv cache and TLB flush. */
unsigned int mmu_set_l1_section(unsigned int va, unsigned int entry)
{
    unsigned int idx = va >> 20;
    unsigned int old = g_mmu_l1_table[idx];
    int saved;

    g_mmu_l1_table[idx] = entry;
    saved = (int)rtos_control_interrupts(-1);
    cache_clean_inv_drain_b();
    mmu_tlb_inv_mva(va);
    __asm__ volatile(
        "nop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\tnop\n\t"
        ::: "memory"
    );
    rtos_control_interrupts((unsigned int)saved);
    return old;
}

/* 0x0000E49C: initialize keypad controller MMIO, scan buffer, HISR, and VIC IRQ 17. */
void boot_keypad_init(void)
{
    volatile unsigned int *kp = (volatile unsigned int *)0x900E0000u;
    unsigned char *st = g_keypad_state;
    unsigned int i;
    unsigned int old;

    kp[0] &= ~3u;
    kp[1] = 0xFFFF0B09u;
    for (i = 0u; i < 9u; i++)
        *(unsigned short *)(st + i * 2u) = 0u;
    g_keypad_ptr = 0x00020F7Cu;
    kp[0x30 / 4] = 0x000FFFFFu;
    kp[0x34 / 4] = 0u;
    kp[0x3C / 4] = 0x000FFFFFu;
    kp[0x40 / 4] = 0u;
    if (Hisr_Create(st + 32, "keypadH", (unsigned int)keypad_hisr_handler,
                     st[20], (unsigned int)(st + 124), 2048u) == 0) {
        if (Lisr_Register((int)vic_get_irq_bit(17), (unsigned int)keypad_irq_activate, &old) == 0) {
            kp[3] = 1u;
            kp[0] = ~0xC000u;
            memset(st + 24, 0, 8u);
            kp[2] = 7u;
            vic_select_irq(17);
            vic_enable_irq(17);
        } else {
            nu_delete_obj_b478(st + 32);
        }
    }
    *(unsigned int *)(st + 120) = 0u;
}

/* 0x0000EE90: run SDRAM bus, address-line, and pattern tests across 16 MB with temp MMU remap. */
int sdram_run_memtest(void)
{
    unsigned int saved[16];
    unsigned int base = 0x10000000u;
    unsigned int i;
    int rc = 0;

    for (i = 0u; i < 16u; i++) {
        unsigned int va = base + (i << 20);
        saved[i] = mmu_set_l1_section(va, va | 0xC12u);
    }
    rtos_get_clock();
    if (!sdram_data_bus_test(1)) {
        rc = -1;
    } else if (!sdram_data_bus_test(0)) {
        rc = -2;
    } else {
        rtos_get_clock();
        rtos_get_clock();
        if (!sdram_addr_bus_test(1u)) {
            rc = -3;
        } else if (!sdram_addr_bus_test(0u)) {
            rc = -4;
        } else {
            rtos_get_clock();
            rtos_get_clock();
            sdram_write_pattern(19u);
            rtos_get_clock();
            rtos_get_clock();
            if (!sdram_verify_pattern(19u))
                rc = -5;
            else
                rtos_get_clock();
        }
    }
    for (i = 0u; i < 16u; i++)
        mmu_set_l1_section(base + (i << 20), saved[i]);
    return rc;
}

/* 0x0000F800: configure default console drv7 block (0x414, 0x414) and flush pending RX bytes. */
void console_reset_and_flush(void)
{
    unsigned int cfg[9];
    unsigned int pad;
    unsigned char ch;

    (void)pad;
    drv7_get_config_32(get_flag_a402a72c(), cfg);
    cfg[0] = 0x414u;
    cfg[1] = 0x414u;
    drv7_set_config_32(get_flag_a402a72c(), cfg);
    while (call_8138_flag())
        call_8194_flag(&ch);
}

extern unsigned int g_irq_tbl_9438[];
extern unsigned char g_nu_9544[];
extern unsigned int drv18_cmd_3f5(unsigned int idx);
extern int Sem_Obtain(void *sem, int timeout);
extern int Sem_Release(void *sem);
extern int Dyn_Deallocate(void *p);
extern int Dyn_Allocate(unsigned int pool, void *out, unsigned int size, unsigned int suspend);
extern int wdog_disable(void);
extern unsigned int drv24_get_u32_3e9(unsigned int idx);
extern unsigned int drv24_get_u32_3eb(unsigned int idx);
extern int nand_read_skip_bad(void *dst, unsigned int len, unsigned int src, unsigned int p0, unsigned int p1, void *cb);
extern int boot_verify_signed_block(void *buf, unsigned int *len);
extern void tlv_parse_fw_header(void *buf, unsigned int len, unsigned int arg);
extern void nu_sleep_task(unsigned int ticks);
extern int wdog_sp805_init(unsigned int mode);
extern void thunk_d438(void);
extern unsigned int drv23_get_u32_3fd(void);
extern unsigned int drv23_get_u32_3ec(void);
extern int drv23_cmd_3fe(void *p);
extern int drv23_cmd_3ed(void *p);
extern void drv22_set_pair_3e9(unsigned int a, void *b);
extern void drv22_set_u32_3ec(unsigned int val);
extern unsigned int drv22_get_u32_3ed(void);
extern unsigned int irq_table_get_handler(unsigned int idx, unsigned int fallback);
extern void irq_table_set_default(unsigned int idx, void *p);
extern void irq_table_set_handler(unsigned int idx, void *p);
extern void mmu_init_sdram_tables(void);
extern void *fastboot_cache_get(void);
extern void fastboot_cache_clear(void);
extern int fastboot_header_valid(void);
extern int fastboot_verify_segments_crc(unsigned int *out);
extern void vic_clear_all_irqs(void);
extern unsigned int rtos_get_clock(void);
extern int sdram_run_memtest(void);
extern int boot_xmodem_download(unsigned int part, const char *name, int check_batt, int (*abort_cb)(void));
extern void boot_countdown_reboot(unsigned int a0, unsigned int a1, unsigned int a2);
extern void console_reset_and_flush(void);
extern int Dyn_Create_Pool(void *pool, const char *name, void *addr, unsigned int size, unsigned int min_alloc, unsigned int opt);
extern void set_var_a70c(unsigned int val);
extern unsigned char g_nu_fc68[];
extern unsigned char g_nu_cc18[];
extern int drv_call_e8bc(unsigned int part, void *out, unsigned int cb);
extern int boot_jump_to_image(void *hdr);
extern int device_id_format(char *out, unsigned int max);
extern unsigned char pack_nibbles_fad8(void);
extern int device_id_format_chip_hex(char *out, unsigned int max);
extern unsigned int crc32_update_byte(unsigned int crc, unsigned char b);
extern unsigned int crc32_finish(unsigned int crc);
extern volatile unsigned int g_var_ec00;
extern void panic_code_16(void) __attribute__((noreturn));
extern void console_printf(const char *fmt, ...);

struct IsrMgr {
    unsigned int init;
    struct {
        unsigned int id;
        unsigned int cb;
    } slots[33];
    unsigned int sema[10];
    unsigned char prio;
    unsigned char pad[3];
    unsigned int hisr[22];
    unsigned char stack[4096];
};
#define g_isrmgr (*(struct IsrMgr *)g_irq_tbl_9438)

extern void hisr_2d7c_trigger(void);

/* 0x00002B5C: tear down IRQ slot manager, disable IRQ 8, delete semaphore. */
int isrmgr_deinit(void)
{
    int r = (int)g_isrmgr.init;
    unsigned int prev = 0u;

    if (!r)
        return 0;
    r = Lisr_Register((int)vic_get_irq_bit(8), 0u, &prev);
    if (r == 0) {
        nu_delete_obj_b478(g_isrmgr.hisr);
        vic_disable_irq(8);
        r = Sem_Obtain(g_isrmgr.sema, -1);
        if (r == 0) {
            int i;
            for (i = 0; i < 33; i++) {
                g_isrmgr.slots[i].cb = 0u;
                g_isrmgr.slots[i].id = 255u;
            }
            r = Sem_Release(g_isrmgr.sema);
            if (r == 0)
                r = Sem_Delete(g_isrmgr.sema);
            g_isrmgr.init = 0u;
        }
    }
    return r;
}

/* 0x00002C00: register handler in IRQ slot table under semaphore lock. */
int isrmgr_register_slot(unsigned int slot, unsigned int handler, unsigned int *old_out)
{
    int r;

    if (g_isrmgr.init == 0u)
        return -110;
    if (slot > 32u)
        return -112;
    r = Sem_Obtain(g_isrmgr.sema, -1);
    if (r == 0) {
        if (old_out)
            *old_out = g_isrmgr.slots[slot].cb;
        g_isrmgr.slots[slot].cb = handler;
        g_isrmgr.slots[slot].id = drv18_cmd_3f5(slot);
        return Sem_Release(g_isrmgr.sema);
    }
    return r;
}

/* 0x00003124: read image payload via 0x11EF0 with word-bswap or plain memcpy. */
int boot_read_image_payload(const unsigned int *desc, unsigned char *dst)
{
    const unsigned int *dst_ent = (const unsigned int *)desc[1];
    const unsigned int *src_ent = (const unsigned int *)desc[0];

    if (src_ent[8] != dst_ent[8] && ((const unsigned char *)desc)[8] == 3u) {
        unsigned int len = src_ent[7];
        unsigned int base = drv24_get_u32_3e9(0u);
        if ((unsigned char)nand_read_skip_bad(dst, len, base + src_ent[8], 0u, 0u, 0) != 0u) {
            unsigned int aligned = len & 0x3FFFCu;
            unsigned int i;
            for (i = 0u; i != aligned; i += 4u) {
                unsigned int v = *(unsigned int *)(dst + i);
                *(unsigned int *)(dst + i) =
                    (v >> 24) | ((v & 0x00FF0000u) >> 8) | ((v & 0x0000FF00u) << 8) | (v << 24);
            }
        } else {
            memcpy_thunk(dst, (const void *)dst_ent[8], dst_ent[7]);
            return -104;
        }
    } else {
        memcpy_thunk(dst, (const void *)dst_ent[8], dst_ent[7]);
    }
    return 0;
}

/* 0x00003768: load, validate, and process mf-data partition. */
void boot_load_mf_data(unsigned int *ctx)
{
    unsigned int len = drv24_get_u32_3eb(0u);
    void *buf = 0;

    if (Dyn_Allocate(
            ctx[5], &buf, len, 0u) == 0) {
        unsigned int base = drv24_get_u32_3e9(0u);
        if ((unsigned char)nand_read_skip_bad(buf, len, base, 0u, 0u, 0) != 0u
            && boot_verify_signed_block(buf, &len) != 0) {
            ctx[27] = (unsigned int)"mf-data{validated}";
            tlv_parse_fw_header(buf, len, 0u);
        } else {
            memset(buf, 0, len);
        }
    }
    if (buf)
        Dyn_Deallocate((void *)(buf));
}

/* 0x0000D5DC: print recovery banner, wait 60x100ms, enter recovery mode. */
void boot_enter_recovery(void)
{
    unsigned int i = 60u;

    console_printf("Entering Recovery Mode.\r\n");
    wdog_disable();
    while (i-- != 0u) {
        console_printf("Waiting to connect...\r\n");
        nu_sleep_task(100u);
    }
    wdog_sp805_init(2u);
    thunk_d438();
}

/* 0x0000D624: allocate buffer from pool 3, run drv23 cmd 0x3FE, invoke handler. */
void boot_run_drv23_exec(void)
{
    unsigned int sz = drv23_get_u32_3fd();
    void *buf = 0;

    if (sz != 0u) {
        unsigned int pool = irq_table_get_handler(3u, 0u);
        if (Dyn_Allocate(
                pool, &buf, sz, 0u) == 0) {
            if (drv23_cmd_3fe(buf) == 0)
                call_fn_ptr((void (*)(void))buf);
            Dyn_Deallocate((void *)(buf));
        }
    }
}

/* 0x0000D760: load drv23 table into drv22, init SDRAM, print size in MB. */
void boot_init_dram_table(void)
{
    unsigned int count = drv23_get_u32_3ec();
    unsigned int bytes = count << 3;
    unsigned int size_mb;
    void *buf;

    if (bytes != 0u) {
        unsigned int pool = irq_table_get_handler(3u, 0u);
        if (Dyn_Allocate(
                pool, &buf, bytes, 0u) == 0) {
            if (drv23_cmd_3ed(buf) == 0)
                drv22_set_pair_3e9(count, buf);
            Dyn_Deallocate((void *)(buf));
            buf = 0;
        }
    }
    drv22_set_u32_3ec(fastboot_header_valid() == 0 ? 1u : 0u);
    size_mb = drv22_get_u32_3ed();
    mmu_init_sdram_tables();
    console_printf("DRAM size: %d MB\r\n", size_mb);
}

/* 0x0000D7F4: verify fastboot cache CRC and jump to resume vector if valid. */
void boot_fastboot_resume(void)
{
    void (**hdr)(void) = (void (**)(void))fastboot_cache_get();
    unsigned int bad_blk = 0u;

    if (!fastboot_header_valid())
        return;
    if (fastboot_verify_segments_crc(&bad_blk) != 0) {
        if (hdr[2]) {
            console_printf("Fastboot resuming\r\n");
            wdog_disable();
            vic_clear_all_irqs();
            *(volatile unsigned int *)0x900D000Cu = 1u;
            hdr[2]();
            return;
        }
        console_printf("No resume function, revert to normal boot\r\n");
    } else {
        console_printf("CRC mismatch for block: %d ...Going for normal boot\r\n", bad_blk);
    }
    fastboot_cache_clear();
}

/* 0x0000D888: run SDRAM memory test and print Pass/FAIL reason. */
extern const char g_boot_100_msg[];
int boot_sdram_memtest(void)
{
    int rc;

    console_printf("SDRAM memory test:   ");
    rtos_get_clock();
    rc = (int)(signed char)(unsigned char)sdram_run_memtest();
    rtos_get_clock();
    if (rc == 0) {
        console_printf("Pass");
        console_printf("\n\r");
        return 1;
    }
    console_printf("FAIL");
    switch (rc) {
    case -1: console_printf(" TI_B1_DATA_0"); break;
    case -2: console_printf(" TI_B1_DATA_1"); break;
    case -3: console_printf(" TI_B1_ADDRESS_0"); break;
    case -4: console_printf(" TI_B1_ADDRESS_1"); break;
    case -5: console_printf(" TI_B1_DATA_ARRAY"); break;
    default: break;
    }
    console_printf(g_boot_100_msg);
    return 0;
}

/* 0x0000D9A0: flush UART and download via XMODEM, reboot or enter error handler. */
void boot_xmodem_update_or_reboot(unsigned int a0, unsigned int a1)
{
    console_reset_and_flush();
    if (boot_xmodem_download(a0, a1, 0u, 0u) != 0)
        boot_countdown_reboot(5u, 3u, 0u);
    else
        thunk_d438();
}

/* 0x0000DD50: create SYSMEM/DPRMEM pools, register in IRQ table, clear SDRAM tail. */
int sys_create_mem_pools(void *sysmem_base)
{
    int r = Dyn_Create_Pool(g_nu_fc68, "SYSMEM", sysmem_base, 29692u, 50u, 6u);

    if (r == 0)
        r = Dyn_Create_Pool(g_nu_cc18, "DPRMEM", (void *)0xA8000000u, 153600u, 50u, 6u);
    irq_table_set_default(0u, g_nu_fc68);
    irq_table_set_default(1u, g_nu_fc68);
    irq_table_set_handler(3u, g_nu_cc18);
    if (r == 0) {
        set_var_a70c(1u);
        r = wdog_sp805_init(2u);
        set_var_a70c(0u);
    }
    mmu_set_l1_section(0xA4000000u, ((0xA4000000u >> 20) << 20) | 0xC1Au);
    return r;
}

/* 0x0000E708: load partition header/image via e8bc, verify via e6a4, and jump. */
void boot_load_and_exec_part(unsigned int part, const char *name, unsigned int cb)
{
    volatile unsigned int guard = g_var_ec00;
    unsigned int hdr[33];

    if (drv_call_e8bc(part, hdr, cb) != 0) {
        unsigned short *led = (unsigned short *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
        led[7] = 2u;
        boot_jump_to_image(hdr);
        led = (unsigned short *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
        led[7] = 3u;
        call_fn_ptr((void (*)(void))hdr[8]);
    } else {
        console_printf("Error reading/validating from %s partition\r\n", name);
    }
    if (guard != g_var_ec00)
        panic_code_16();
}

/* 0x0000F144: format and print device ID string. */
void boot_print_device_id(void)
{
    char buf[53];
    volatile unsigned int guard = g_var_ec00;

    device_id_format(buf, 53u);
    console_printf("Device ID: %s\n", buf);
    if (guard != g_var_ec00)
        panic_code_16();
}

/* 0x0000F99C: format device ID (3 hex nibbles + body + 8-hex CRC32). */
int device_id_format(char *out, unsigned int max)
{
    unsigned int i, crc, n;

    if (max <= 52u)
        return -1;
    memset(out, 0, max);
    u32_to_hex_str(pack_nibbles_fad8(), out, 3u);
    n = (unsigned char)((unsigned char)device_id_format_chip_hex(out + 3, (unsigned char)(max - 3u)) + 3u);
    crc = 0x37A52D19u;
    for (i = 0u; i < n; i++)
        crc = crc32_update_byte(crc, (unsigned char)out[i]);
    u32_to_hex_str(crc32_finish(crc), out + (signed char)(unsigned char)n, 8u);
    return (signed char)(unsigned char)(n + 8u);
}

extern unsigned int g_sdram_init_a618[];
extern unsigned int g_nand_geom[];
extern unsigned int sdram_total_size(void);
extern void sdram_set_init_table(const unsigned int *ctx, unsigned int count, const void *src);
extern void sdram_replay_init_table(unsigned int arg);
extern int spi_nand_read_otp_page1(void *out);
extern void *memset(void *s, int c, unsigned int n);
extern char *strncpy(char *dst, const char *src, unsigned int n);
extern void vic_select_irq(int idx);
extern unsigned int vic_get_irq_bit(int idx);
extern void uart_hisr_handler(void);
extern int snprintf_wrapper(char *buf, unsigned int size, const char *fmt, ...);
extern unsigned int call_f40c_21(void);
extern unsigned int call_f40c_24(void);
extern unsigned int poll_f43c_5120(void);
extern int xmodem_recv_packet(unsigned char *buf, unsigned int avail, unsigned char pkt, int (*cb)(void));

/* 0x00003BC0: SDRAM init driver ioctl dispatch (1, 7, 100..101, 1001..1005). */
void sdram_drv_ioctl(const unsigned int *drv, unsigned int *req)
{
    unsigned int cmd = req[0];
    const unsigned int *ctx = (const unsigned int *)drv[7];

    req[2] = 0u;
    if (cmd == 1001u) {
        sdram_set_init_table(ctx, req[3], (const void *)req[4]);
    } else if ((int)cmd > 1001) {
        if (cmd == 1003u) {
            if (g_sdram_init_a618[0] && req[4])
                memcpy_thunk((void *)req[4], (const void *)g_sdram_init_a618[0], g_sdram_init_a618[1] << 3);
            else
                req[2] = (unsigned int)-15;
        } else if (cmd == 1002u) {
            req[3] = g_sdram_init_a618[1];
        } else if (cmd == 1004u) {
            sdram_replay_init_table(req[3]);
        } else if (cmd == 1005u) {
            req[3] = sdram_total_size();
        } else {
            req[2] = (unsigned int)-6;
        }
    } else if (cmd == 7u) {
        if (g_sdram_init_a618[0]) {
            Dyn_Deallocate((void *)(g_sdram_init_a618[0]));
            g_sdram_init_a618[0] = 0u;
        }
    } else if (cmd == 1u) {
        g_sdram_init_a618[1] = 0u;
        if (g_sdram_init_a618[0]) {
            Dyn_Deallocate((void *)(g_sdram_init_a618[0]));
            g_sdram_init_a618[0] = 0u;
        }
    } else if (cmd != 100u && cmd != 101u) {
        req[2] = (unsigned int)-6;
    }
}

/* 0x00003F04: probe NAND OTP page 1 and populate g_nand_geom. */
int nand_probe_otp_geom(void)
{
    volatile unsigned int guard = g_var_ec00;
    unsigned char otp[104];
    int rc = spi_nand_read_otp_page1(otp);
    char *name_buf = (char *)&g_nand_geom[11];

    memset(g_nand_geom, 0, 44u);
    if (rc != 0) {
        g_nand_geom[3] = 11u;
        g_nand_geom[6] = 1024u;
        g_nand_geom[4] = 64u;
        g_nand_geom[5] = 64u;
        g_nand_geom[7] = 0u;
        g_nand_geom[10] = (unsigned int)name_buf;
        strncpy(name_buf, "Not Present", 64u);
    } else {
        unsigned int psz = *(unsigned int *)(otp + 80);
        int shift = 0;
        while (psz != 0u) {
            psz >>= 1;
            shift++;
        }
        memset(name_buf, 0, 64u);
        g_nand_geom[4] = *(unsigned short *)(otp + 84);
        g_nand_geom[5] = *(unsigned int *)(otp + 92);
        g_nand_geom[3] = (unsigned int)(shift - 1);
        g_nand_geom[6] = *(unsigned int *)(otp + 96);
        g_nand_geom[7] = 0u;
        g_nand_geom[10] = (unsigned int)name_buf;
        memcpy_thunk(name_buf, otp + 32, 12u);
    }
    ((unsigned char *)g_nand_geom)[36] = 15u;
    g_nand_geom[8] = 0u;
    if (guard != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x00008540: initialize UART channel slot HISR and register VIC IRQ handler. */
int uart_slot_init_irq(unsigned int ch, unsigned int irq)
{
    volatile unsigned int guard = g_var_ec00;
    int rc;

    if (ch <= 1u) {
        unsigned char *slot = g_irq_slots_a738 + 352u * ch;
        if (*(unsigned int *)(slot + 348) != 0u) {
            rc = 0;
        } else {
            int old_int = rtos_control_interrupts(-1);
            char name[8];
            unsigned int prev;
            *(unsigned int *)slot = irq;
            snprintf_wrapper(name, 8u, "uart_%d", ch + 1u);
            Hisr_Create(slot + 4, name, (void (*)(void))uart_hisr_handler, 2u, slot + 92, 256u);
            *(unsigned int *)(slot + 88) = ch;
            vic_select_irq((unsigned char)irq);
            rc = Lisr_Register((int)vic_get_irq_bit((unsigned char)irq), (unsigned int)uart_irq_dispatch, &prev);
            *(unsigned int *)(slot + 348) = 1u;
            rtos_control_interrupts(old_int);
        }
    } else {
        rc = -51;
    }
    if (guard != g_var_ec00)
        panic_code_16();
    return rc;
}

/* 0x0000F708: XMODEM receive loop reading 128/1024-byte packets. */
signed char xmodem_recv_stream(unsigned char *buf, int max_len, int *received, int (*abort_cb)(void))
{
    unsigned char *cur = buf;
    unsigned char pkt = 1u;
    int r;

    *received = 0;
    poll_f43c_5120();
    call_f40c_21();
    for (;;) {
        do {
            if (abort_cb && abort_cb())
                return -5;
            r = xmodem_recv_packet(cur, max_len - *received, pkt, abort_cb);
        } while (r == -2);
        if (r == -4)
            continue;
        if (r == -3)
            return -3;
        if (r == 128) {
            cur += 128;
            *received += 128;
        } else if (r == 1024) {
            cur += 1024;
            *received += 1024;
        } else if (r == 1) {
            return 0;
        } else {
            poll_f43c_5120();
            call_f40c_24();
            call_f40c_24();
            return (signed char)r;
        }
        pkt = (unsigned char)(pkt + 1u);
    }
}

extern unsigned char g_isrmgr_prio_956c;
extern unsigned char g_isrmgr_stack_95c8[];
extern unsigned char g_l2_e000[];
extern unsigned char g_l2_e400[];
extern unsigned char g_l2_e800[];
extern int Sem_Create(void *sem, const char *name, unsigned int init, unsigned char type);
extern void isrmgr_hisr_handler(void);
extern void sub_00002D7C(void);
extern void vic_enable_irq(int idx);
extern unsigned char sum8_checksum(const unsigned char *buf, unsigned short len);
extern unsigned int call_f40c_6(void);
extern int serial_rx_read_byte_timeout(unsigned char *out, unsigned int timeout);
extern unsigned int div_ceil_64k(unsigned int size);
extern void fill_64k_pages(void *tbl, unsigned int idx, unsigned int val);
extern unsigned int get_cached_clamp127(void);
extern void mmu_unmap_ap0_sections(void);

/* 0x00002C7C: initialize ISRMGR HISR, semaphore, IRQ 8 handler, and slot table. */
int isrmgr_init(void)
{
    int rc;
    unsigned int prev;

    if (g_isrmgr.init != 0u)
        return -111;
    rc = Hisr_Create(g_isrmgr.hisr, "ioHISR", isrmgr_hisr_handler,
                      g_isrmgr.prio, g_isrmgr.stack, 4096u);
    if (rc != 0)
        return rc;
    rc = Sem_Create(g_isrmgr.sema, "ISRMGR", 1u, 6u);
    if (rc != 0) {
        nu_delete_obj_b478(g_isrmgr.hisr);
        return rc;
    }
    rc = Lisr_Register((int)vic_get_irq_bit(8), (unsigned int)hisr_2d7c_trigger, &prev);
    if (rc != 0) {
        nu_delete_obj_b478(g_isrmgr.hisr);
        Sem_Delete(g_isrmgr.sema);
        return rc;
    }
    {
        int i;
        for (i = 0; i < 33; i++) {
            g_isrmgr.slots[i].cb = 0u;
            g_isrmgr.slots[i].id = 255u;
        }
    }
    vic_select_irq(8);
    vic_enable_irq(8);
    g_isrmgr.init = 1u;
    return 0;
}

/* 0x0000F548: receive a single XMODEM 128B or 1024B packet with checksum verification. */
int xmodem_recv_packet(unsigned char *dst, unsigned int avail, unsigned char exp_pkt, int (*abort_cb)(void))
{
    unsigned char hdr[4];
    unsigned short pkt_len, i;
    signed short rc;

    if (avail < 1024u) {
        poll_f43c_5120();
        return -3;
    }
    for (;;) {
        int retries = 0;
        for (;;) {
            if (abort_cb && abort_cb())
                return -5;
            if (serial_rx_read_byte_timeout(&hdr[3], 10u) != 0)
                break;
            retries++;
            poll_f43c_5120();
            call_f40c_21();
            if (retries == 5) {
                rc = -1;
                goto err_out;
            }
        }
        if (hdr[3] == 4u) {
            call_f40c_6();
            return 1;
        }
        if (hdr[3] != 1u && hdr[3] != 2u) {
            rc = -2;
            goto err_out;
        }
        pkt_len = (hdr[3] == 2u) ? 1024u : 128u;
        if (!serial_rx_read_byte_timeout(&hdr[2], 2u) || !serial_rx_read_byte_timeout(&hdr[1], 2u)) {
            rc = -4;
            goto err_out;
        }
        if (hdr[2] != (unsigned char)(~hdr[1])) {
            rc = -2;
            goto err_out;
        }
        for (i = 0u; i < pkt_len; i++) {
            if (!serial_rx_read_byte_timeout(&dst[i], 2u)) {
                rc = -4;
                goto err_out;
            }
        }
        if (!serial_rx_read_byte_timeout(&hdr[0], 2u)) {
            rc = -4;
            goto err_out;
        }
        if (hdr[0] != sum8_checksum(dst, pkt_len)) {
            rc = -2;
            goto err_out;
        }
        if (hdr[2] == exp_pkt) {
            call_f40c_6();
            return (signed short)pkt_len;
        }
        if (hdr[2] == (unsigned char)(exp_pkt - 1u)) {
            call_f40c_6();
            continue;
        }
        rc = -2;
        goto err_out;
    }
err_out:
    poll_f43c_5120();
    if (rc != -3)
        call_f40c_21();
    return rc;
}

/* 0x000110A4: build L2 page tables and map SDRAM top/bottom sections in L1 MMU table. */
void mmu_init_sdram_tables(void)
{
    unsigned int sdram_end = (get_cached_clamp127() << 20) + 0x10000000u;
    unsigned int pa = sdram_end - 0x10000u;
    unsigned int count, i, rem, cur_idx;

    zero_u32_array((unsigned int *)g_l2_e000, 256u);
    zero_u32_array((unsigned int *)g_l2_e400, 256u);
    zero_u32_array((unsigned int *)g_l2_e800, 256u);
    count = div_ceil_64k(0x100000u);
    for (i = count; i != 0u; i--) {
        fill_64k_pages(g_l2_e400, i - 1u, (pa & 0xFFFF0000u) | 0xFF1u);
        pa -= 0x10000u;
    }
    rem = div_ceil_64k(65024u);
    cur_idx = count - 1u - rem;
    {
        unsigned int pa2 = pa - (rem << 16);
        while (count != 0u) {
            fill_64k_pages(g_l2_e000, cur_idx, (pa2 & 0xFFFF0000u) | 0xFFDu);
            cur_idx--;
            pa2 -= 0x10000u;
            count--;
        }
    }
    for (i = rem; i != 0u; i--) {
        fill_64k_pages(g_l2_e800, i - 1u, (pa & 0xFFFF0000u) | 0xFFDu);
        pa -= 0x10000u;
    }
    mmu_set_l1_section(0x18000000u, ((unsigned int)g_l2_e800 & 0xFFFFFC00u) | 0x11u);
    mmu_set_l1_section(sdram_end - 0x100000u, ((unsigned int)g_l2_e400 & 0xFFFFFC00u) | 0x11u);
    mmu_set_l1_section(sdram_end - 0x200000u, ((unsigned int)g_l2_e000 & 0xFFFFFC00u) | 0x11u);
    {
        unsigned int va = sdram_end - 0x300000u;
        while (va >= 0x11E00000u) {
            mmu_set_l1_section(va, (va & 0xFFF00000u) | 0xC1Eu);
            va -= 0x100000u;
        }
    }
    mmu_unmap_ap0_sections();
    mmu_set_l1_section(0x17F00000u, 0x17F00032u);
}

extern int drv_call_12004(unsigned int part, void *buf, unsigned int len);
extern int drv_call_11e90(unsigned int part);
extern int batt_is_ok(void);

/* 0x0000E09C: download partition image over XMODEM, erase partition, and flash. */
int boot_xmodem_download(unsigned int part, const char *name, int check_batt, int (*abort_cb)(void))
{
    unsigned char *buf = (unsigned char *)0x10000000u;
    int received = 0;
    int ok;

    if (part == 0u) {
        unsigned int pool = irq_table_get_handler(3u, 0u);
        unsigned int sz = drv24_get_u32_3eb(0u);
        if (Dyn_Allocate(
                pool, &buf, sz, 0u) != 0) {
            console_printf("Could not allocate buffer for download. Abort transfer.\r\n");
            return 0;
        }
    }
    console_printf("\n\rReady to download %s software...\n\n\r", name);
    console_printf("Begin XMODEM file transfer.\n\r");
    {
        unsigned int part_sz = drv24_get_u32_3eb(part);
        int err = (int)(unsigned char)xmodem_recv_stream(buf, (int)(part_sz + 1024u), &received, abort_cb);
        if (err != 0) {
            console_printf("Download error: %d", err);
            console_printf("\n\rHalting due to download error.\n\r");
            memset(buf, 0, drv24_get_u32_3eb(part));
            ok = 0;
        } else {
            nu_sleep_task(20u);
            if (check_batt == 0 || batt_is_ok() != 0) {
                console_printf("Erasing %s partition.\n\r", name);
                ok = drv_call_11e90(part);
                if (ok != 0) {
                    console_printf("Updating %s partition with %d bytes.\n\r", name, received);
                    ok = drv_call_12004(part, buf, (unsigned int)received);
                    if (ok != 0) {
                        console_printf("%s partition has been updated.", name);
                        ok = 1;
                    } else {
                        console_printf("Fatal error updating %s partition.", name);
                    }
                } else {
                    console_printf("Fatal error erasing %s partition", name);
                }
            } else {
                console_printf("batteries are low - NAND not programmed.");
                ok = 0;
            }
        }
    }
    if (part == 0u)
        Dyn_Deallocate((void *)(buf));
    return ok;
}

/* 0x00008644: format and send print request (cmd 1002) to channel handle. */
extern int drv_ioctl(void *drv, void *req);
extern void thunk_13b50_0(char *dst, const char *fmt, unsigned int ap);

int console_vprintf_ch(unsigned int ch, const char *fmt, unsigned int ap)
{
    unsigned int req[10];
    char *buf = 0;
    void *dev = drv7_get_handle(ch);

    if (dev == 0)
        return -6;
    req[0] = 1002u;
    req[1] = 0u;
    if (Dyn_Allocate(*(unsigned int *)((unsigned char *)dev + 20), &buf, 1024u, 0u) != 0)
        buf = 0;
    if (buf != 0) {
        thunk_13b50_0(buf, fmt, ap);
        req[9] = (unsigned int)buf;
    } else {
        req[9] = (unsigned int)fmt;
    }
    drv_ioctl(dev, req);
    if (buf != 0)
        Dyn_Deallocate(buf);
    return (int)req[2];
}

/* 0x000094DC: snapshot 3 SP804 dual-timer blocks and clear enable bit 7. */
void timer_save_sp804_all(unsigned int *out)
{
    volatile unsigned int *bases[3];
    unsigned char i;
    unsigned char idx;

    bases[0] = (volatile unsigned int *)0x90010000u;
    bases[1] = (volatile unsigned int *)0x900C0000u;
    bases[2] = (volatile unsigned int *)0x900D0000u;
    if (out == 0)
        return;
    idx = 0u;
    for (i = 0u; i < 3u; i++) {
        volatile unsigned int *b = bases[i];
        unsigned char j;

        out[12u + i] = b[0x80u / 4u];
        for (j = 0u; j < 2u; j++) {
            unsigned int ctrl_off = (j != 0u) ? (0x28u / 4u) : (0x08u / 4u);
            unsigned int load_off = (j != 0u) ? (0x20u / 4u) : 0u;

            out[idx] = b[ctrl_off];
            out[idx + 6u] = b[load_off];
            b[ctrl_off] &= ~0x80u;
            idx = (unsigned char)(idx + 1u);
        }
    }
}

/* 0x0000D438: disable watchdog, wait for ON key, clear ship mode, reset/sleep. */
extern void boot_set_ship_mode(int enable);
extern int pmu_flag_7180_is_zero(void);
extern int boot_reboot_or_poweroff(int a, int b);

int boot_wait_on_key_reset(void)
{
    unsigned short i = 10u;

    wdog_disable();
    while (i-- != 0u)
        nu_sleep_task(100u);
    boot_set_ship_mode(1);
    while (pmu_flag_7180_is_zero() == 0)
        nu_sleep_task(5u);
    console_printf("On key pressed!\r\n");
    boot_set_ship_mode(0);
    return boot_reboot_or_poweroff(0, 0);
}

/* 0x000091C8: UART driver ioctl dispatcher (cmds 1, 7, 1000..1006). */
extern int uart_reset_after_loopback(void *ctx);
extern int uart_write_words_fifo(void *ctx, int a, int b, int c, int d, int e, unsigned int buf, unsigned int len, unsigned int flags);
extern int uart_read_words_fifo(void *ctx, int a, int b, int c, int d, int e, unsigned int buf, unsigned int len, unsigned int flags);
extern int uart_configure_line_fifo(void *ctx, int a, int b, int c, int d, int e, unsigned int flags);
extern int uart_configure_and_read_28(void *ctx, int a, int b, int c, int d, int e, unsigned int flags);

void uart_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    unsigned int cmd = req[0];
    unsigned int *wrap = (unsigned int *)drv[7];
    void *ctx = (void *)wrap[19];

    req[2] = 0u;
    if (cmd == 1002u) {
        int *p = (int *)req[4];
        unsigned int n = (unsigned int)uart_write_words_fifo(
            ctx, p[0], p[1], p[2], p[3], p[4], req[9], req[7], req[1]);

        req[8] = n;
        if (n != req[7])
            req[2] = (unsigned int)-50;
    } else if (cmd < 1002u) {
        if (cmd == 7u) {
            return;
        } else if (cmd == 1u) {
            uart_reset_after_loopback(ctx);
        } else if (cmd == 1000u) {
            uart_read_status_regs(ctx, (void *)req[4]);
        } else if (cmd == 1001u) {
            int *p = (int *)req[4];

            req[2] = (unsigned int)uart_configure_line_fifo(
                ctx, p[0], p[1], p[2], p[3], p[4], req[1]);
        } else {
            req[2] = (unsigned int)-6;
        }
    } else if (cmd == 1004u) {
        int *p = (int *)req[4];
        unsigned int n = (unsigned int)uart_read_words_fifo(
            ctx, p[0], p[1], p[2], p[3], p[4], req[9], req[7], req[1]);

        req[8] = n;
        if (n != req[7])
            req[2] = (unsigned int)-50;
    } else if (cmd == 1005u) {
        uart_set_loopback_en(ctx, 1);
    } else if (cmd == 1006u) {
        uart_set_loopback_en(ctx, 0);
    } else if (cmd == 1003u) {
        int *p = (int *)req[4];
        int res = uart_configure_and_read_28(ctx, p[0], p[1], p[2], p[3], p[4], req[1]);

        if (res < 0) {
            req[2] = (unsigned int)res;
            req[3] = 0u;
        } else {
            req[3] = (unsigned int)res;
            req[2] = 0u;
        }
    } else {
        req[2] = (unsigned int)-6;
    }
}

/* 0x00003430: parse firmware TLV header fields into info struct. */
extern unsigned int tlv_next_entry(unsigned int p, unsigned int rem);
extern unsigned int read_be16_mask_100d8(unsigned int p);
extern unsigned int tlv_read_len(unsigned int p);
extern unsigned int asn1_skip_hdr_100c0(unsigned int p);

static unsigned int read_be32_trunc(unsigned int src, unsigned int len, void *dst)
{
    unsigned char *b;
    unsigned int v;
    unsigned int n = (len >= 4u) ? 4u : len;

    memcpy_thunk(dst, (const void *)src, n);
    b = (unsigned char *)dst;
    v = ((unsigned int)b[0] << 24) | ((unsigned int)b[1] << 16) |
        ((unsigned int)b[2] << 8) | (unsigned int)b[3];
    *(unsigned int *)dst = v;
    return v;
}

void tlv_parse_fw_header(void *buf_p, unsigned int len, unsigned int arg)
{
    unsigned int buf = (unsigned int)buf_p;
    unsigned int *out = (unsigned int *)arg;
    unsigned char *info = (unsigned char *)out[0];
    unsigned int p = tlv_next_entry(buf, len);

    while (p != 0u) {
        unsigned int tag = read_be16_mask_100d8(p);
        unsigned int flen = tlv_read_len(p);
        unsigned int val = asn1_skip_hdr_100c0(p);

        if (tag == 0x5600u) {
            unsigned char tmp[4];

            memcpy_thunk(tmp, (const void *)val, 4u);
            *(unsigned int *)(info + 16) =
                ((unsigned int)tmp[0] << 24) | ((unsigned int)tmp[1] << 16) |
                ((unsigned int)tmp[2] << 8) | (unsigned int)tmp[3];
        } else if (tag > 0x5600u) {
            if (tag == 0x5720u) {
                read_be32_trunc(val, flen, info + 40);
            } else if (tag == 0x5730u) {
                read_be32_trunc(val, flen, info + 48);
            } else if (tag == 0x5700u) {
                read_be32_trunc(val, flen, info + 44);
            } else if (tag == 0x5710u) {
                read_be32_trunc(val, flen, info + 36);
            } else if (tag == 0x5900u) {
                *(unsigned int *)(info + 20) = flen;
                *(unsigned int *)(info + 24) = val - buf;
            }
        } else if (tag == 0x5300u) {
            memset(info + 4, 0, 8u);
            memcpy_thunk(info + 4, (const void *)val, (flen >= 7u) ? 7u : flen);
        } else if (tag == 0x5400u) {
            read_be32_trunc(val, flen, info + 12);
        } else if (tag == 0x5500u) {
            *(unsigned int *)(info + 28) = flen;
            *(unsigned int *)(info + 32) = val - buf;
        } else if (tag == 0x5100u) {
            unsigned short v;

            memcpy_thunk(info, (const void *)val, (flen >= 2u) ? 2u : flen);
            v = *(unsigned short *)info;
            *(unsigned short *)info = (unsigned short)((v >> 8) | (v << 8));
        } else if (tag == 0x5200u) {
            unsigned short v;

            memcpy_thunk(info + 2, (const void *)val, (flen >= 2u) ? 2u : flen);
            v = *(unsigned short *)(info + 2);
            *(unsigned short *)(info + 2) = (unsigned short)((v >> 8) | (v << 8));
        }
        p = tlv_next_entry(p, buf + len - p);
    }
    ((unsigned char *)out)[8] = 3u;
}

/* 0x00007B1C: UART/serial driver ioctl dispatcher (cmds 1, 7, 100..103, 1001..1006). */
extern unsigned char g_uart_err_a720;
extern unsigned int g_uart_rx_buf_a724;
extern unsigned int g_uart_tx_buf_a728;
extern int thunk_add68_7e7c(void *ctx, unsigned int buf);
extern void clear_stats_48_64(void *ctx);
extern int RingBuf_Init(void *q, unsigned int buf, unsigned int len);
extern int uart_tx_task(void *ctx);
extern void set_flag_8360(int val);
extern void boot_print_banner_info(void);
extern void call_82c4_if_enabled(unsigned int drv_wrap, const char *msg);
extern int is_model_101(void);

void serial_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    unsigned int wrap = drv[7];
    unsigned int *ctx = *(unsigned int **)(wrap + 76);
    unsigned int cmd = req[0];
    int rc = 0;

    g_uart_err_a720 = 0u;
    req[2] = 0u;
    req[6] = (unsigned int)&g_uart_err_a720;

    if (cmd == 1001u) {
        if (req[9] != 0u && req[7] != 0u)
            rc = thunk_89bc(ctx, (const void *)req[9], req[7]);
        if (rc != 0)
            g_uart_err_a720 = 5u;
    } else if (cmd == 1002u) {
        if (req[9] != 0u)
            rc = uart_write_str(ctx, (const char *)req[9]);
        if (rc != 0)
            g_uart_err_a720 = 5u;
    } else if (cmd == 1003u) {
        if (req[9] != 0u)
            rc = uart_write_byte(ctx, *(const unsigned char *)req[9]);
        if (rc != 0)
            g_uart_err_a720 = 5u;
    } else if (cmd == 1004u) {
        if (req[9] == 0u)
            g_uart_err_a720 = 7u;
        else if (thunk_add68_7e7c(ctx, req[9]) != 0)
            g_uart_err_a720 = 6u;
    } else if (cmd == 1005u) {
        if (uart_not_has_44((unsigned char *)ctx) == 0)
            g_uart_err_a720 = 8u;
    } else if (cmd == 1006u) {
        clear_stats_48_64(ctx);
    } else if (cmd == 103u) {
        req[3] = ((*(unsigned int *)(ctx[0] + 24u) & 8u) != 0u) ? 2u : 0u;
    } else if (cmd == 100u || cmd == 101u) {
        return;
    } else if (cmd == 1u) {
        if (*(unsigned int *)(wrap + 12) == 0u) {
            unsigned int pool = req[7];

            Dyn_Allocate(pool, &g_uart_rx_buf_a724, ctx[31], 0u);
            if (g_uart_rx_buf_a724 == 0u) {
                g_uart_err_a720 = 3u;
            } else {
                Dyn_Allocate(pool, &g_uart_tx_buf_a728, ctx[32], 0u);
                if (g_uart_tx_buf_a728 == 0u) {
                    g_uart_err_a720 = 3u;
                } else {
                    unsigned int base;
                    unsigned int flag;

                    if (RingBuf_Init(ctx + 24, g_uart_rx_buf_a724, ctx[31]) != 0)
                        g_uart_err_a720 = 3u;
                    if (RingBuf_Init(ctx + 17, g_uart_tx_buf_a728, ctx[32]) != 0)
                        g_uart_err_a720 = 3u;
                    clear_stats_48_64(ctx);
                    if (uart_slot_init_irq(*(unsigned char *)(wrap + 104), ctx[1]) != 0)
                        g_uart_err_a720 = 1u;
                    if (uart_tx_task(ctx) != 0)
                        g_uart_err_a720 = 4u;
                    base = !is_model_101() ? 0xA403F600u : 0xA4012EB0u;
                    flag = *(unsigned int *)(base + 104u);
                    if (flag == 1u) {
                        set_flag_8360(1);
                    } else {
                        set_flag_8360(0);
                        flag = 0u;
                    }
                    if (*(unsigned int *)(wrap + 104) == flag) {
                        *(unsigned int *)(wrap + 12) = 1u;
                        if (*(unsigned int *)(wrap + 80) != 0u)
                            boot_print_banner_info();
                        call_82c4_if_enabled(wrap, "\r\nBeginning driver initialization...\r\n");
                    }
                }
            }
        }
    } else if (cmd == 7u) {
        if (*(unsigned int *)(wrap + 12) != 0u) {
            while (uart_has_60((unsigned char *)ctx) == 0)
                ;
            if (g_uart_rx_buf_a724 != 0u) {
                Dyn_Deallocate((void *)g_uart_rx_buf_a724);
                g_uart_rx_buf_a724 = 0u;
            }
            if (g_uart_tx_buf_a728 != 0u) {
                Dyn_Deallocate((void *)g_uart_tx_buf_a728);
                g_uart_tx_buf_a728 = 0u;
            }
            uart_unlock_8778((unsigned char *)ctx);
        }
    } else {
        g_uart_err_a720 = 1u;
        req[2] = (unsigned int)-6;
        return;
    }

    if (g_uart_err_a720 != 0u)
        req[2] = (unsigned int)-1;
}
