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

/* 0x0000174C: return 1 if IRQ slot index is within 0..32. */
int is_valid_slot_32(unsigned int slot)
{
    return slot <= 32U;
}

/* 0x00003A94: read bit 8 of SDRAM controller register +0x04. */
int sdram_get_reg4_bit8(void *unused)
{
    (void)unused;
    return (int)((g_sdram_ctrl[1] & 0x100U) >> 8);
}

/* 0x00007954: zero an 8-byte {u16, u16, u32} nvlog entry. */
void zero_pair_struct(unsigned int *p)
{
    unsigned short *h = (unsigned short *)p;
    p[1] = 0;
    h[0] = 0;
    h[1] = 0;
}

/* 0x00007FBC: return cached console/debug flag g_flag_a402a72c. */
unsigned char get_flag_a402a72c(void)
{
    return g_flag_a402a72c;
}

/* 0x00008734: clear UART stat words at offsets +0x30..+0x40. */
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

/* 0x00008B64: read bit 1 of serial status register +0x18. */
unsigned int serial_status_bit1(struct SerialWrap *s)
{
    return (s->regs[6] >> 1) & 1U;
}

/* 0x00008B78: read bit 0 of serial status register +0x18. */
unsigned int serial_status_bit0(struct SerialWrap *s)
{
    return s->regs[6] & 1U;
}

/* 0x00008B88: read bit 0 of serial register +0x24. */
unsigned int serial_reg9_bit0(struct SerialWrap *s)
{
    return s->regs[9] & 1U;
}

/* 0x00009478: read inverted low 16 bits of timer2 register +0x24. */
unsigned int timer2_read_inv16(void)
{
    return (unsigned short)(~g_timer2[9]);
}

/* 0x0000E2AC: test whether keypad matrix key (row, col) is pressed. */
unsigned int keypad_is_key_pressed(unsigned int row, unsigned int col)
{
    return (g_keypad_state.rows[row] & (1U << col));
}

/* 0x0000E468: return keypad state field at offset +0x78. */
unsigned int keypad_get_78(void)
{
    return g_keypad_state.field_78;
}

/* 0x0000F888: return initial CRC-32 accumulator (0xFFFFFFFF). */
unsigned int crc32_init(void)
{
    return 0xFFFFFFFFU;
}

/* 0x0000F890: finalize CRC-32 accumulator (bitwise complement). */
unsigned int crc32_finish(unsigned int crc)
{
    return ~crc;
}

/* 0x000117D0: convert low 4-bit nibble to uppercase ASCII hex digit. */
unsigned int hex_nibble(unsigned int v)
{
    v &= 0xFU;
    if (v <= 9U)
        return v + '0';
    return v + ('A' - 10U);
}
