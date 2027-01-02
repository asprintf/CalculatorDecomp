#ifndef WATCHDOG_H
#define WATCHDOG_H

/* SP805 watchdog. */

/* Registers of the ARM SP805. */
struct WdogRegs {
    unsigned int load;              /* +0x00 */
    unsigned int value;             /* +0x04 */
    unsigned int control;           /* +0x08 */
    unsigned int int_clear;         /* +0x0C */
    unsigned int pad_10[764];
    unsigned int lock;              /* +0xC00: WDOG_UNLOCK allows writes, anything else forbids them */
};

#define WDOG ((volatile struct WdogRegs *)0x90060000u)

#define WDOG_UNLOCK  0x1ACCE551u

int wdog_disable(void);
int wdog_sp805_init(unsigned char flag);

#endif /* WATCHDOG_H */
