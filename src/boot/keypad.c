/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Keypad driver: key state, chords, digits and interrupts. */

#include "keypad.h"
#include "libc.h"
#include "nucleus/nucleus.h"
#include "timer.h"
#include "vic.h"

struct KeyPair { unsigned char row, col; };

/* Layout of g_keypad_keys (rom_tables.c). A chord holds up to four keys; row 0xFF ends it. */
struct KeypadTable {
    struct KeyPair ctrl[4];
    struct KeyPair esc_menu_minus[4];
    struct KeyPair doc_enter_minus[4];
    struct KeyPair doc_enter_2[4];
    struct KeyPair doc_enter_ee[4];
    struct KeyPair empty[4];
    struct KeyPair enter;
    struct KeyPair digits[10];
    struct KeyPair mfg_data[4];       /* Doc + Enter + 0 */
    struct KeyPair recovery[4];       /* Flag + Var + 0 */
    struct KeyPair boot_loader[4];    /* Flag + Var + 3 */
};

#define KEYPAD_TABLE ((const struct KeypadTable *)g_keypad_ptr)

struct KeypadState {
    unsigned short rows[9];      /* +0x00: last scan, one bit per column */
    unsigned char pad_12[2];     /* +0x12 */
    unsigned char hisr_prio;     /* +0x14 */
    unsigned char pad_15[3];     /* +0x15 */
    unsigned int lock[2];        /* +0x18: for TCT_Protect */
    unsigned int hisr[22];       /* +0x20 */
    unsigned int scan_done;      /* +0x78: set after the first scan */
    unsigned char stack[2048];   /* +0x7C: for the HISR */
};

extern unsigned int g_keypad_ptr;
extern const unsigned char g_keypad_keys[];

struct KeypadState g_keypad_state = { { 0 } };

/* wait until <= 4 keys pressed (up to 20 x 10 ms). */
void keypad_wait_release(void)
{
    unsigned int i = 0;

    keypad_wait_ready();
    while (keypad_total_pressed() > 4u && i < 20u) {
        i++;
        TCC_Task_Sleep(10);
        keypad_wait_ready();
    }
}

/* count set bits in a 32-bit integer. */
unsigned char popcount_u32(unsigned int x)
{
    unsigned char count = 0;

    while (x != 0) {
        count += (unsigned char)(x & 1u);
        x >>= 1;
    }
    return count;
}

/* sum popcounts across 9 keypad halfwords. */
unsigned char keypad_total_pressed(void)
{
    unsigned char total = 0;
    unsigned int i;

    for (i = 0u; i < 9u; i++)
        total = (unsigned char)(total + popcount_u32(g_keypad_state.rows[i]));
    return total;
}

/* test whether keypad matrix key (row, col) is pressed. */
unsigned int keypad_is_key_pressed(unsigned int row, unsigned int col)
{
    return g_keypad_state.rows[row] & (1U << col);
}

/* check whether keypad matches exact chord of (row, col) pairs terminated by 0xFF. */
int keypad_match_chord(const struct KeyPair *pairs)
{
    unsigned char i = 0u;

    if (!keypad_total_pressed())
        return 0;
    while (i < 4u) {
        unsigned char r = pairs[i].row;
        if (r == 0xFFu)
            break;
        if (!keypad_is_key_pressed(r, pairs[i].col))
            return 0;
        i++;
    }
    return keypad_total_pressed() == i;
}

/* Ctrl is the only key pressed. Like the other functions here named after keys, it has no caller in the
   boot ROM; later boot stages seem to share this table. */
int keypad_only_ctrl(void)
{
    return keypad_match_chord(KEYPAD_TABLE->ctrl);
}

/* Flag + Var + 0: recovery mode. */
int keypad_chord_recovery(void)
{
    return keypad_match_chord(KEYPAD_TABLE->recovery);
}

/* Doc + Enter + 0: download manufacturing data. */
int keypad_chord_mfg_data(void)
{
    return keypad_match_chord(KEYPAD_TABLE->mfg_data);
}

/* Doc + Enter + EE: documented by TI as the maintenance menu, which a later stage handles. */
int keypad_chord_doc_enter_ee(void)
{
    return keypad_match_chord(KEYPAD_TABLE->doc_enter_ee);
}

/* Flag + Var + 3: download the boot loader. */
int keypad_chord_boot_loader(void)
{
    return keypad_match_chord(KEYPAD_TABLE->boot_loader);
}

/* Doc + Enter + 2: on older models, download Boot2 over the serial port (Hackspire). */
int keypad_chord_doc_enter_2(void)
{
    return keypad_match_chord(KEYPAD_TABLE->doc_enter_2);
}

/* Doc + Enter + Minus: download a diagnostic image over the serial port (Hackspire). */
int keypad_chord_doc_enter_minus(void)
{
    return keypad_match_chord(KEYPAD_TABLE->doc_enter_minus);
}

/* Esc + Menu + Minus: toggle diagnostics (Hackspire). */
int keypad_chord_esc_menu_minus(void)
{
    return keypad_match_chord(KEYPAD_TABLE->esc_menu_minus);
}

/* Enter is the only key pressed. */
int keypad_only_enter(void)
{
    const struct KeypadTable *tbl = KEYPAD_TABLE;
    unsigned char col = tbl->enter.col;
    unsigned char row = tbl->enter.row;

    if (keypad_total_pressed() != 1u)
        return 0;
    return keypad_is_key_pressed(row, col) != 0;
}

/* check that digit key n (0..9) is the only one pressed. */
int keypad_only_digit(unsigned int n)
{
    if (n <= 9u) {
        const struct KeypadTable *tbl = KEYPAD_TABLE;
        unsigned char col = tbl->digits[n].col;
        unsigned char row = tbl->digits[n].row;

        if (keypad_total_pressed() == 1u)
            return keypad_is_key_pressed(row, col) != 0;
    }
    return 0;
}

/* return 1 once the first key scan has finished. */
unsigned int keypad_scan_done(void)
{
    return g_keypad_state.scan_done;
}

/* replace the saved key matrix. */
void keypad_set_state(const void *src)
{
    memcpy(g_keypad_state.rows, src, 18);
}

void keypad_copy_state(void *dst)
{
    memcpy(dst, g_keypad_state.rows, 18);
}

/* Registers of the keypad controller. */
struct KeypadRegs {
    unsigned int ctrl;              /* +0x00: scan mode in bits 0-1, row delay and scan delay in APB cycles */
    unsigned int size;              /* +0x04: rows in bits 0-7, columns in bits 8-15 */
    unsigned int int_status;        /* +0x08: KEYPAD_INT_*, write 1 to clear */
    unsigned int int_enable;        /* +0x0C: KEYPAD_INT_* */
    unsigned short rows[16];        /* +0x10: one bit per column */
    unsigned int gpio[4];           /* +0x30 */
    unsigned int touchpad_int_enable;/* +0x40 */
};

#define KEYPAD ((volatile struct KeypadRegs *)0x900E0000u)

#define KEYPAD_INT_SCAN_DONE  0x1u
#define KEYPAD_INT_ALL        0x7u

/* clear the key state, install the interrupt handler and start scanning 9 rows of 11 columns. */
void boot_keypad_init(void)
{
    struct KeypadState *st = &g_keypad_state;
    unsigned int i;
    unsigned int old;

    KEYPAD->ctrl &= ~3u;
    KEYPAD->size = 0xFFFF0B09u;
    for (i = 0u; i < 9u; i++)
        st->rows[i] = 0u;
    g_keypad_ptr = (unsigned int)g_keypad_keys;
    KEYPAD->gpio[0] = 0x000FFFFFu;
    KEYPAD->gpio[1] = 0u;
    KEYPAD->gpio[3] = 0x000FFFFFu;
    KEYPAD->touchpad_int_enable = 0u;
    if (TCC_Create_HISR(st->hisr, "keypadH", (unsigned int)keypad_hisr_handler,
                     st->hisr_prio, st->stack, 2048u) == 0) {
        if (TCC_Register_LISR((int)vic_get_irq_bit(17), (unsigned int)keypad_irq_activate, &old) == 0) {
            KEYPAD->int_enable = KEYPAD_INT_SCAN_DONE;
            KEYPAD->ctrl = ~0xC000u;
            memset(st->lock, 0, 8u);
            KEYPAD->int_status = KEYPAD_INT_ALL;
            vic_select_irq(17);
            vic_enable_irq(17);
        } else {
            TCC_Delete_HISR(st->hisr);
        }
    }
    st->scan_done = 0u;
}

void keypad_irq_activate(void)
{
    vic_disable_irq(17);
    TCT_Activate_HISR(g_keypad_state.hisr);
}

/* keypad IRQ handler — snapshot scan registers and re-enable IRQ 17. */
void keypad_hisr_handler(void)
{
    if (KEYPAD->int_status & KEYPAD_INT_SCAN_DONE) {
        int i;

        TCT_Protect(g_keypad_state.lock);
        for (i = 0; i < 9; i++)
            g_keypad_state.rows[i] = ((const unsigned short *)KEYPAD->rows)[i];
        g_keypad_state.scan_done = 1u;
        TCT_Unprotect();
    }
    KEYPAD->int_status = KEYPAD_INT_ALL;
    vic_enable_irq(17);
}

int keypad_wait_ready(void)
{
    poll_until_timeout(keypad_scan_done, 0, 0x666u);
    return keypad_total_pressed() != 0;
}
