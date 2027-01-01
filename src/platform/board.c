/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Board GPIO pins, idle measurement and driver broadcasts. */

#include "board.h"
#include "drv.h"
#include "gpio.h"
#include "nucleus/nucleus.h"
#include "pmu.h"
#include "pmu_client.h"
#include "timer.h"

extern unsigned char g_var_ec1c;
extern unsigned long long g_stat_ec38;
extern unsigned long long g_stat_ec40;

void nop_12e7c(void) {}

/* return which of the given bits are set in the SHA-256 block's register 0xCC000008. */
unsigned int sha256_hw_test_reg8(unsigned int mask)
{
    return *(volatile unsigned int *)0xCC000008u & mask;
}

void drv15_enable_10(void) { drv15_set_u32_3ea(10); }

/* set the GPIO mode flag and return the old value. */
unsigned char gpio_swap_ec1c_mode(unsigned char val)
{
    unsigned char old = g_var_ec1c;

    g_var_ec1c = val;
    return old;
}

void nop_12eb0(void) {}

void gpio_pins_28_27_off(void)
{
    drv18_cmd_3ea(28, 0);
    drv18_cmd_3ea(27, 0);
}

void gpio_set_ec1c_mode(int on)
{
    gpio_pins_28_27_off();
    if (on)
        g_var_ec1c = 3;
    else
        g_var_ec1c = 0;
}

void gpio_pin28_clr(void) { drv18_cmd_3ee(28, 0); }

void gpio_pin27_set(void) { drv18_cmd_3ee(27, 1); }

void gpio_pin27_clr(void) { drv18_cmd_3ee(27, 0); }

/* measure GPIO/drv15 transition timing into 64-bit counters ec30/ec38/ec40. */
void pmu_idle_measure_cb(void)
{
    static const unsigned char lut[2] = { 11u, 10u };
    unsigned int saved = TCT_Control_Interrupts((unsigned int)-1);
    unsigned int d = Drv_Query_Max_Cmd67();

    if (d == 2u || drv15_get_u32_402() == 0u) {
        unsigned char mode;
        unsigned int code;
        unsigned int t0, t1, res;

        gpio_pin28_clr();
        mode = g_var_ec1c;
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
            res = drv15_xfer_u8_403((unsigned char)code);
            gpio_pin27_clr();
            t1 = timer2_read_inv16_thunk();
            switch (res) {
            case 9u:  g_stat_ec30 += (t1 - t0) & 0xFFFFu; break;
            case 10u: g_stat_ec38 += (t1 - t0) & 0xFFFFu; break;
            case 11u: g_stat_ec40 += (t1 - t0) & 0xFFFFu; break;
            default: break;
            }
        }
    }
    TCT_Control_Interrupts(saved);
}

void gpio_pin28_set(void) { drv18_cmd_3ee(28, 1); }

void gpio_pin28_pulse(void)
{
    drv18_cmd_3ee(28, 0);
    drv18_cmd_3ea(28, 1);
}

void gpio_pin28_enable_if_flag(void)
{
    gpio_pin28_set();
    if (g_var_ec1c)
        drv15_cmd_404();
}

void gpio_pin28_pulse_13(void)
{
    gpio_pin28_pulse();
    drv15_set_u32_401(13);
}

void gpio_pin28_reset_12(void)
{
    gpio_pin28_pulse();
    drv15_set_u32_401(12);
    gpio_pins_28_27_off();
}

int drv_11cb0_cmd_66(void)
{
    struct DrvReq req;
    req.cmd = 0x66u;
    req.flags = 0;
    Drv_Broadcast_Request(&req, 1);
    return req.status;
}

int drv_11cb0_cmd_65(void)
{
    struct DrvReq req;
    req.cmd = 0x65u;
    req.flags = 0;
    Drv_Broadcast_Request(&req, 0);
    return req.status;
}

int drv_11cb0_cmd_64(void)
{
    struct DrvReq req;
    req.cmd = 0x64u;
    req.flags = 0;
    Drv_Broadcast_Request(&req, 1);
    return req.status;
}
