/* CFLAGS: -Os -fstack-protector */
/* Board GPIO pins, sleep while idle, and suspend and resume broadcasts. */

#include "board.h"
#include "crypt_sha.h"
#include "drv.h"
#include "gpio.h"
#include "nucleus/nucleus.h"
#include "pmu.h"
#include "pmu_client.h"
#include "timer.h"

extern unsigned char g_idle_sleep_mode;
extern unsigned long long g_idle_slow_ticks;
extern unsigned long long g_idle_deep_ticks;

void sha256_clock_off(void) {}

/* return which of the given bits are set in the write-allow register. */
unsigned int sha256_hw_test_reg8(unsigned int mask)
{
    return SHA->write_allow & mask;
}

void sha256_clock_on(void) { pmu_cmd_periph_on(10); }

/* set how deep the idle task may sleep and return the old value. */
unsigned char idle_swap_sleep_mode(unsigned char val)
{
    unsigned char old = g_idle_sleep_mode;

    g_idle_sleep_mode = val;
    return old;
}

void board_nop(void) {}

void gpio_pins_28_27_output(void)
{
    gpio_set_direction(28, 0);
    gpio_set_direction(27, 0);
}

void idle_enable_sleep(int on)
{
    gpio_pins_28_27_output();
    if (on)
        g_idle_sleep_mode = 3;
    else
        g_idle_sleep_mode = 0;
}

void gpio_pin28_clr(void) { gpio_set_output(28, 0); }

void gpio_pin27_set(void) { gpio_set_output(27, 1); }

void gpio_pin27_clr(void) { gpio_set_output(27, 0); }

/* idle task hook: sleep as deep as the drivers allow and add up the time spent in each mode. The boot ROM also
   shows it on two pins: GPIO 28 is low while idle, GPIO 27 high while asleep. */
void idle_enter_cb(void)
{
    static const unsigned char modes[2] = { PMU_MODE_IDLE_DEEP, PMU_MODE_IDLE_SLOW };
    unsigned int saved = TCT_Control_Interrupts((unsigned int)-1);
    unsigned int busy = Drv_Query_Max_Busy();

    if (busy == 2u || pmu_cmd_apply_pending_freq() == 0u) {
        unsigned char mode;
        unsigned int code;
        unsigned int start, now, res;

#ifndef BOOTLOADER
        gpio_pin28_clr();
#endif
        mode = g_idle_sleep_mode;
        if (mode != 0u) {
            if (mode == 1u) {
                code = PMU_MODE_IDLE;
            } else {
                if (busy == 0u && mode == 2u)
                    busy = 1u;
                if (busy <= 1u)
                    code = modes[busy];
                else
                    code = PMU_MODE_IDLE;
            }
            start = timer2_read_ticks_thunk();
#ifndef BOOTLOADER
            gpio_pin27_set();
#endif
            res = pmu_cmd_enter_sleep((unsigned char)code);
#ifndef BOOTLOADER
            gpio_pin27_clr();
#endif
            now = timer2_read_ticks_thunk();
            switch (res) {
            case PMU_MODE_IDLE:      g_idle_ticks += (now - start) & 0xFFFFu; break;
            case PMU_MODE_IDLE_SLOW: g_idle_slow_ticks += (now - start) & 0xFFFFu; break;
            case PMU_MODE_IDLE_DEEP: g_idle_deep_ticks += (now - start) & 0xFFFFu; break;
            default: break;
            }
        }
    }
    TCT_Control_Interrupts(saved);
}

void gpio_pin28_set(void) { gpio_set_output(28, 1); }

void gpio_pin28_pulse(void)
{
    gpio_set_output(28, 0);
    gpio_set_direction(28, 1);
}

void idle_exit_cb(void)
{
#ifndef BOOTLOADER
    gpio_pin28_set();
#endif
    if (g_idle_sleep_mode)
        pmu_cmd_restore_clocks();
}

void board_halt(void)
{
    gpio_pin28_pulse();
    pmu_cmd_set_mode(PMU_MODE_HALT);
}

void board_power_off(void)
{
#ifdef BOOTLOADER
    pmu_cmd_set_mode(PMU_MODE_POWER_OFF);
#else
    gpio_pin28_pulse();
    pmu_cmd_set_mode(PMU_MODE_POWER_OFF);
    gpio_pins_28_27_output();
#endif
}

int drv_broadcast_cmd_102(void)
{
    struct DrvReq req;
    req.cmd = 0x66u;
    req.timeout = 0;
    Drv_Broadcast_Request(&req, 1);
    return req.status;
}

int drv_broadcast_resume(void)
{
    struct DrvReq req;
    req.cmd = 0x65u;
    req.timeout = 0;
    Drv_Broadcast_Request(&req, 0);
    return req.status;
}

int drv_broadcast_suspend(void)
{
    struct DrvReq req;
    req.cmd = 0x64u;
    req.timeout = 0;
    Drv_Broadcast_Request(&req, 1);
    return req.status;
}
