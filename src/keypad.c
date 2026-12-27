/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */

#include <stdarg.h>
#include "drv.h"
#include "fatal_err.h"
#include "libc.h"
#include "nand.h"
#include "nand_geom.h"
#include "ncs.h"
#include "pmu.h"
#include "rom_misc.h"
#include "tlv.h"
#include "uart.h"
#include "vic.h"
#include "vic_fastboot.h"
#include "nucleus/nucleus.h"

extern unsigned short g_keypad_state[];

/* 0x0000E274: sum popcounts across 9 keypad halfwords. */
unsigned char keypad_total_pressed(void)
{
    unsigned char total = 0;
    unsigned int i;

    for (i = 0u; i < 9u; i++)
        total = (unsigned char)(total + popcount_u32(g_keypad_state[i]));
    return total;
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

