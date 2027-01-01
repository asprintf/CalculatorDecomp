/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Board GPIO pins, sleep while idle, and suspend and resume broadcasts. */

#include "board.h"
#include "drv.h"
#include "gpio.h"
#include "nucleus/nucleus.h"
#include "pmu.h"
#include "pmu_client.h"
#include "timer.h"

extern unsigned char g_idle_sleep_mode;
extern unsigned long long g_idle_ticks_mode10;
extern unsigned long long g_idle_ticks_mode11;

void sha256_clock_off(void) {}

/* return which of the given bits are set in the SHA-256 block's register 0xCC000008. */
unsigned int sha256_hw_test_reg8(unsigned int mask)
{
    return *(volatile unsigned int *)0xCC000008u & mask;
}

void sha256_clock_on(void) { pmu_cmd_periph_on(10); }

/* set how deep the idle task may sleep and return the old value. */
unsigned char idle_swap_sleep_mode(unsigned char val)
{
    unsigned char old = g_idle_sleep_mode;

    g_idle_sleep_mode = val;
    return old;
}

void nop_12eb0(void) {}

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

/* idle task hook: sleep as deep as the drivers allow and add up the time spent in each mode. GPIO 28 is low
   while idle, GPIO 27 high while asleep. */
void idle_enter_cb(void)
{
    static const unsigned char lut[2] = { 11u, 10u };
    unsigned int saved = TCT_Control_Interrupts((unsigned int)-1);
    unsigned int d = Drv_Query_Max_Busy();

    if (d == 2u || pmu_cmd_apply_pending_freq() == 0u) {
        unsigned char mode;
        unsigned int code;
        unsigned int t0, t1, res;

        gpio_pin28_clr();
        mode = g_idle_sleep_mode;
        if (mode != 0u) {
            if (mode == 1u) {
                code = 9u;
            } else {
                if (d == 0u && mode == 2u)
                    d = 1u;
                if (d <= 1u)
                    code = lut[d];
                else
                    code = 9u;
            }
            t0 = timer2_read_inv16_thunk();
            gpio_pin27_set();
            res = pmu_cmd_enter_sleep((unsigned char)code);
            gpio_pin27_clr();
            t1 = timer2_read_inv16_thunk();
            switch (res) {
            case 9u:  g_idle_ticks_mode9 += (t1 - t0) & 0xFFFFu; break;
            case 10u: g_idle_ticks_mode10 += (t1 - t0) & 0xFFFFu; break;
            case 11u: g_idle_ticks_mode11 += (t1 - t0) & 0xFFFFu; break;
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
    gpio_pin28_set();
    if (g_idle_sleep_mode)
        pmu_cmd_restore_clocks();
}

void gpio_pin28_pulse_13(void)
{
    gpio_pin28_pulse();
    pmu_cmd_set_mode(13);
}

void gpio_pin28_reset_12(void)
{
    gpio_pin28_pulse();
    pmu_cmd_set_mode(12);
    gpio_pins_28_27_output();
}

int drv_broadcast_cmd_102(void)
{
    struct DrvReq req;
    req.cmd = 0x66u;
    req.flags = 0;
    Drv_Broadcast_Request(&req, 1);
    return req.status;
}

int drv_broadcast_resume(void)
{
    struct DrvReq req;
    req.cmd = 0x65u;
    req.flags = 0;
    Drv_Broadcast_Request(&req, 0);
    return req.status;
}

int drv_broadcast_suspend(void)
{
    struct DrvReq req;
    req.cmd = 0x64u;
    req.flags = 0;
    Drv_Broadcast_Request(&req, 1);
    return req.status;
}
