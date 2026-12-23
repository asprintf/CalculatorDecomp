/* CFLAGS: -Os */
/* Small thunks, lookup stubs, and empty hooks across the BootROM. */

extern const unsigned int g_table_3a40[6];
extern void sub_00003A58(void);
extern void sub_00002B5C(void);
extern void sub_00009AD0(void *p);
extern void sub_000098B4(void *p);
extern void sub_000099FC(void *p, int val);
extern void sub_000089BC(void);
extern void sub_00007E7C(void *p);
extern unsigned int timer2_read_inv16(void);
extern void sub_00009498(unsigned int ms);
extern void sub_00013138(void);
extern void sub_0000D438(void);
extern void sub_0000D958(void);
extern void sub_0000D4D8(void);
extern void drv23_get_u16_3ea(void);
extern void drv23_get_u16_3eb(void);
extern int sub_0000FD64(void);
extern void sub_00013B50(int a, int b, int c, int d);
extern void sub_000172D4(void);
extern void *memset(void *dst, int c, unsigned int n);
extern void sub_00009814(int code);
extern void *drv_open(int id, unsigned int arg);
extern void sub_000121CC(unsigned int tag, unsigned int arg);
extern void sub_00012248(unsigned int tag, unsigned int arg);
extern void sub_0000291C(int pin, int val);
extern void sub_00007780(int code);
extern int stub_zero_df6c(void);
extern int is_model_cx2(void);
extern void thunk_d438(void);
extern int is_model_101(void);
extern void call_8264_flag(void *arg);
extern unsigned int __aeabi_uidiv(unsigned int n, unsigned int d);
extern unsigned int __aeabi_uidivmod(unsigned int n, unsigned int d);
extern unsigned int nu_elapsed_ticks(void);
extern void sub_0000166C(int *a, int *b, unsigned char *c);
extern unsigned int sub_0000F40C(int code);
extern int stub_zero_de80(int id);
extern unsigned int call_8138_flag(void);
extern void call_8194_flag(unsigned char *out);
extern void sub_00008708(const char *fmt, ...);
extern void sub_0000D9A0(int a, const char *s);
extern int drv15_get_u32_40a(void);
extern void sub_0000DCCC(void);
extern void sub_00013A30(void);
extern void sub_00009E48(void *p);
extern void sub_00019EE8(void *p);
extern void *memcpy_thunk(void *dst, const void *src, unsigned int n);
extern unsigned int g_ncs_fe44;
extern unsigned int g_var_8360;
extern const char g_build_date_str[];
extern const char g_boot_mfg_msg[];
extern const char g_boot_mfg_arg[];
extern const char g_boot_pct_msg[];
extern const char g_boot_100_msg[];
extern const char g_boot_f3a0_msg[];
extern unsigned int g_var_ec00;
extern int sub_0000DEDC(void);
extern void misc_cache_chip_id(void);
extern unsigned int g_misc_id;
extern void sub_00007018(void);
extern void sub_00007020(void);
extern void sub_00007028(void);
extern unsigned int g_var_a70c;
extern void sub_00002A48(int pin, int val);
extern unsigned char g_var_ec1c;
extern void drv15_cmd_404(void);
extern void sub_000073C8(int v);
extern unsigned int nand_geom_page_size(void);
extern unsigned int sub_00003EB8(void);
extern unsigned int g_nand_map[];
extern unsigned int g_nand_stats[];
extern unsigned int drv_get_total_size(void);
extern unsigned int drv_get_info_18(void);
extern unsigned int nand_stats_get(int idx);
extern void sub_00005994(int a, int b);
extern void sub_000059F4(int b);
extern void get_var_cc5c_addr(void);
extern void sub_000098B4_2(void);
extern void sub_000099FC_2(void);
extern void sub_00009AD0_2(void);
extern unsigned int rtos_get_clock(void);

/* 0x00001B1C */
void thunk_2b5c(void) { sub_00002B5C(); }

/* 0x00003A40 */
unsigned int get_table_3a40(unsigned int idx)
{
    if (idx <= 5u)
        return g_table_3a40[idx];
    return 0;
}

/* 0x00003E34 */
void model_init_3e34(void)
{
    if (is_model_cx2())
        sub_00003A58();
}

/* 0x00004064 */
void thunk_add16_9ad0(unsigned char *p) { sub_00009AD0(p + 16); }

/* 0x00004620 */
unsigned int nand_div_page_size(unsigned int n)
{
    return __aeabi_uidiv(n, nand_geom_page_size());
}

/* 0x00004748 */
unsigned int nand_block_parity_4096(unsigned int n)
{
    return (__aeabi_uidiv(n, sub_00003EB8()) & 1u) ? 0x1000u : 0u;
}

/* 0x0000591C */
unsigned int nand_map_scaled(int idx)
{
    return g_nand_map[idx] * drv_get_total_size();
}

/* 0x00005938 */
void nand_stats_add_scaled(int map_idx, int stat_idx)
{
    g_nand_stats[stat_idx] = nand_stats_get(stat_idx) + nand_map_scaled(map_idx);
}

/* 0x00005968 */
void nand_stats_update_13(void)
{
    g_nand_stats[14] = g_nand_stats[13];
    g_nand_stats[13] = drv_get_info_18() * drv_get_total_size();
}

/* 0x00005A2C */
void nand_stats_flush(int a, int b)
{
    nand_stats_add_scaled(a, b);
    sub_00005994(a, b);
    sub_000059F4(b);
}

/* 0x00005E24 */
unsigned int clock_calc_5e24(unsigned int cfg)
{
    if (!(cfg & 1u))
        return 0;
    return (cfg >> 24) * __aeabi_uidiv(0x016E3600u, (cfg & 0x1F0000u) >> 16);
}

/* 0x000087D8 */
void thunk_add8_98b4(unsigned char *p) { sub_000098B4(p + 8); }

/* 0x000087E0 */
void thunk_add8_99fc_neg1(unsigned char *p) { sub_000099FC(p + 8, -1); }

/* 0x000087EC */
void thunk_89bc(void) { sub_000089BC(); }

/* 0x00008834 */
void thunk_add68_7e7c(unsigned char *p) { sub_00007E7C(p + 0x44); }

/* 0x00009494 */
unsigned int timer2_read_inv16_thunk(void) { return timer2_read_inv16(); }

/* 0x000094D8 */
void delay_ms_thunk(unsigned int ms) { sub_00009498(ms); }

/* 0x0000D364 */
void nop_d364(unsigned int a) { (void)a; }

/* 0x0000D3C4 */
void thunk_13138_a(void) { sub_00013138(); }

/* 0x0000D3C8 */
void thunk_13138_b(void) { sub_00013138(); }

/* 0x0000D3D8 */
void boot_d3d8(void)
{
    sub_00013138();
    thunk_d438();
}

/* 0x0000D990 */
void boot_d990(void)
{
    sub_0000D958();
    sub_0000D4D8();
}

/* 0x0000D9E8 */
void boot_mfg_install_msg(void)
{
    sub_00013138();
    sub_00008708(g_boot_mfg_msg);
    sub_0000D9A0(0, g_boot_mfg_arg);
}

/* 0x0000DD1C */
void boot_print_pct_dd1c(int pct)
{
    sub_00008708(g_boot_pct_msg, pct);
    if (pct == 100)
        sub_00008708(g_boot_100_msg);
    sub_0000DCCC();
}

/* 0x0000DED8 */
void nop_ded8(void) {}

/* 0x0000F120 */
void nop_f120(void) {}

/* 0x0000F124 */
void zero_160_set_88(unsigned int *p, unsigned int val)
{
    memset(p, 0, 160);
    p[0x88 / 4] = val;
}

/* 0x0000F198 */
int batt_is_low(void)
{
    return stub_zero_de80(3) <= 0xBB7;
}

/* 0x0000F1BC */
int batt_is_ok(void)
{
    return stub_zero_de80(3) > 0xBB8;
}

/* 0x0000F230 */
int pmu_flag_7180_is_zero(void)
{
    return drv15_get_u32_40a() == 0;
}

/* 0x0000F244 */
void wait_pmu_flag_7180(void)
{
    int i;
    for (i = 0; i < 200; i++) {
        if (!pmu_flag_7180_is_zero())
            break;
        delay_ms_thunk(10);
    }
}

/* 0x0000F39C */
void thunk_d438(void) { sub_0000D438(); }

/* 0x0000F3A0 */
void boot_f3a0(unsigned int a, unsigned int b)
{
    sub_00008708(g_boot_f3a0_msg, a);
    nop_d364(b);
    thunk_d438();
}

/* 0x0000F3FC */
unsigned char call_8184_u8(void)
{
    return (unsigned char)call_8138_flag();
}

/* 0x0000F410 */
unsigned int call_f40c_21(void) { return sub_0000F40C(21); }

/* 0x0000F418 */
unsigned int call_f40c_6(void) { return sub_0000F40C(6); }

/* 0x0000F420 */
unsigned int call_f40c_24(void) { return sub_0000F40C(24); }

/* 0x0000F428 */
unsigned char call_81e0_u8(void)
{
    unsigned char b;
    call_8194_flag(&b);
    return b;
}

/* 0x0000F854 */
void nop_f854(void) {}

/* 0x0000F858 */
void record_elapsed_f858(void)
{
    unsigned int t = nu_elapsed_ticks();
    unsigned int *base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    *(volatile unsigned int *)((unsigned char *)base + 0x64) = t;
}

/* 0x0000F8FC */
unsigned char call_166c_u8(void)
{
    int a, b;
    unsigned char c;
    sub_0000166C(&a, &b, &c);
    return c;
}

/* 0x0000FAD0 */
void thunk_30ac(void) { drv23_get_u16_3ea(); }

/* 0x0000FAD4 */
void thunk_3078(void) { drv23_get_u16_3eb(); }

/* 0x0000FAFC */
unsigned char div10_u8(unsigned int x)
{
    return (unsigned char)__aeabi_uidiv(x, 10);
}

/* 0x0000FB10 */
unsigned char mod10_u8(unsigned int x)
{
    return (unsigned char)(x % 10u);
}

/* 0x0000FB5C */
const char *get_build_date_str(void)
{
    return g_build_date_str;
}

/* 0x0000FDCC */
void thunk_fd64(void) { sub_0000FD64(); }

/* 0x0000FDD0 */
int call_fd64_if_5(void)
{
    if (stub_zero_df6c() == 5)
        return sub_0000FD64();
    return 0;
}

/* 0x00010F58 */
unsigned int div_ceil_u32(unsigned int n, unsigned int d)
{
    unsigned int q = n / d;
    if (n % d != 0)
        q++;
    return q;
}

/* 0x00010F88 */
unsigned int div_ceil_64k(unsigned int n) { return div_ceil_u32(n, 0x10000u); }

/* 0x00010F90 */
unsigned int div_ceil_4k(unsigned int n) { return div_ceil_u32(n, 0x1000u); }

/* 0x000113A8 */
void panic_code_16(void) { sub_00009814(16); }

/* 0x000113B0 */
void init_ec00_once(void)
{
    if (!g_var_ec00)
        g_var_ec00 = (unsigned int)sub_0000DEDC();
}

/* 0x00011708 */
int is_model_cx2(void)
{
    misc_cache_chip_id();
    return g_misc_id == 0x202u;
}

/* 0x00011734 */
int is_model_101(void)
{
    misc_cache_chip_id();
    return g_misc_id == 0x101u;
}

/* 0x00011760 */
int is_model_10(void)
{
    misc_cache_chip_id();
    return g_misc_id == 0x10u;
}

/* 0x0001186C */
void call_82c4_if_enabled(const unsigned char *obj, void *arg)
{
    if (obj && *(const unsigned int *)(obj + 0x50))
        call_8264_flag(arg);
}

/* 0x0001195C */
void call_82c4_if_8360(void *arg)
{
    if (g_var_8360)
        call_8264_flag(arg);
}

/* 0x000126D0 */
void warn_121cc(unsigned int arg) { sub_000121CC(0x20524157u, arg); }

/* 0x000126F4 */
void warn_12248(unsigned int arg) { sub_00012248(0x20524157u, arg); }

/* 0x000129B4 */
void *call_11578_20(unsigned int arg) { return drv_open(20, arg); }

/* 0x00012E7C */
void nop_12e7c(void) {}

/* 0x00012E90 */
void call_7780_10(void) { sub_00007780(10); }

/* 0x00012EFC */
void gpio_pin28_clr(void) { sub_0000291C(28, 0); }

/* 0x00012F08 */
void gpio_pin27_set(void) { sub_0000291C(27, 1); }

/* 0x00012F14 */
void gpio_pin27_clr(void) { sub_0000291C(27, 0); }

/* 0x00013030 */
void gpio_pin28_set(void) { sub_0000291C(28, 1); }

/* 0x0001303C */
void gpio_pin28_pulse(void)
{
    sub_0000291C(28, 0);
    sub_00002A48(28, 1);
}

/* 0x0001305C */
void gpio_pin28_enable_if_flag(void)
{
    gpio_pin28_set();
    if (g_var_ec1c)
        drv15_cmd_404();
}

/* 0x00012EB4 */
void gpio_pins_28_27_off(void)
{
    sub_00002A48(28, 0);
    sub_00002A48(27, 0);
}

/* 0x00012ED4 */
void gpio_set_ec1c_mode(int on)
{
    gpio_pins_28_27_off();
    if (on)
        g_var_ec1c = 3;
    else
        g_var_ec1c = 0;
}

/* 0x00013094 */
void gpio_pin28_reset_12(void)
{
    gpio_pin28_pulse();
    sub_000073C8(12);
    gpio_pins_28_27_off();
}

/* 0x00013B48 */
void thunk_13b50_0(int a, int b, int c) { sub_00013B50(a, b, c, 0); }

/* 0x000175D0 */
void thunk_172d4(void) { sub_000172D4(); }

/* 0x0001A670 */
void zero_20_bytes(void *p) { memset(p, 0, 20); }

/* 0x0001C834 */
void zero_704_bytes(void *p) { memset(p, 0, 0x2C0); }

/* 0x0001B774 */
int copy_if_len_eq(void *dst, unsigned int expected, const void *src, unsigned int len)
{
    if (len != expected)
        return 0;
    memcpy_thunk(dst, src, len);
    return 1;
}
