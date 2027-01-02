#ifndef TIMER_H
#define TIMER_H

/* timer driver (6): delays, SP804 save and restore, polling with a timeout. */

/* Registers of an ARM SP804, which holds two timers, with an extra clock select register. */
struct TimerRegs {
    unsigned int load1;             /* +0x00 */
    unsigned int value1;            /* +0x04 */
    unsigned int control1;          /* +0x08: TIMER_CTRL_* */
    unsigned int int_clear1;        /* +0x0C */
    unsigned int pad_10[4];
    unsigned int load2;             /* +0x20 */
    unsigned int value2;            /* +0x24 */
    unsigned int control2;          /* +0x28 */
    unsigned int int_clear2;        /* +0x2C */
    unsigned int pad_30[20];
    unsigned int clock_select;      /* +0x80: 0 APB clock, bit 0 12 MHz, bit 1 32.768 kHz */
};

#define TIMER0_BASE  0x90010000u
#define TIMER1_BASE  0x900C0000u
#define TIMER2_BASE  0x900D0000u
#define TIMER2       ((volatile struct TimerRegs *)TIMER2_BASE)

#define TIMER_CTRL_ENABLE  0x80u

/* Registers of all six timers, kept during a suspend. */
struct TimerSave {
    unsigned int control[6];
    unsigned int load[6];
    unsigned int clock_select[3];
};

unsigned int timer2_read_ticks(void);
unsigned int timer2_read_ticks_thunk(void);
void delay_ms(unsigned int ms);
void delay_ms_thunk(unsigned int ms);
int poll_until_timeout(int (*pred)(), void *arg, unsigned int timeout);
void timer_save_sp804_all(struct TimerSave *save);
void timer_restore_sp804_all(const struct TimerSave *save);

#endif /* TIMER_H */
