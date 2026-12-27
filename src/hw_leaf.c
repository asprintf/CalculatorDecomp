/* CFLAGS: -Os -fno-schedule-insns */
/* Miscellaneous small leaf helpers. */

struct KeypadState {
    unsigned short rows[60];   /* +0x00..0x77 */
    unsigned int field_78;     /* +0x78 */
};

extern volatile unsigned int g_sdram_ctrl[];
extern volatile unsigned int g_timer2[];
extern unsigned char g_flag_a402a72c;
extern const struct KeypadState g_keypad_state;

int is_valid_slot_32(unsigned int slot)
{
    return slot <= 32U;
}

int sdram_get_reg4_bit8(void *unused)
{
    (void)unused;
    return (int)((g_sdram_ctrl[1] & 0x100U) >> 8);
}

void zero_pair_struct(unsigned int *p)
{
    unsigned short *h = (unsigned short *)p;
    p[1] = 0;
    h[0] = 0;
    h[1] = 0;
}

unsigned char get_flag_a402a72c(void)
{
    return g_flag_a402a72c;
}

void clear_stats_48_64(unsigned int *p)
{
    p[16] = 0;
    p[13] = 0;
    p[14] = 0;
    p[12] = 0;
    p[15] = 0;
}

struct SerialWrap {
    volatile unsigned int *regs;
};

unsigned int serial_status_bit1(struct SerialWrap *s)
{
    return (s->regs[6] >> 1) & 1U;
}

unsigned int serial_status_bit0(struct SerialWrap *s)
{
    return s->regs[6] & 1U;
}

unsigned int serial_reg9_bit0(struct SerialWrap *s)
{
    return s->regs[9] & 1U;
}

unsigned int timer2_read_inv16(void)
{
    return (unsigned short)(~g_timer2[9]);
}

unsigned int keypad_is_key_pressed(unsigned int row, unsigned int col)
{
    return (g_keypad_state.rows[row] & (1U << col));
}

unsigned int keypad_get_78(void)
{
    return g_keypad_state.field_78;
}

unsigned int crc32_init(void)
{
    return 0xFFFFFFFFU;
}

unsigned int crc32_finish(unsigned int crc)
{
    return ~crc;
}

unsigned int hex_nibble(unsigned int v)
{
    v &= 0xFU;
    if (v <= 9U)
        return v + '0';
    return v + ('A' - 10U);
}
