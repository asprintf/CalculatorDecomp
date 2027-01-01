/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Reboot countdown and XMODEM-1K/CRC receiver. */

#include "xmodem.h"
#include "app_init.h"
#include "battery.h"
#include "boot.h"
#include "model.h"
#include "nucleus/nucleus.h"
#include "pmu_client.h"
#include "serial_client.h"
#include "sys_stubs.h"
#include "uart.h"

/* Serial receive buffer; the three variables share one section anchor. */
unsigned short g_serial_rx_rd = 0;
unsigned short g_serial_rx_wr = 0;
unsigned char g_serial_rx_data[1040] = { 0 };

/* store the reboot mode, then reset, or power off if the battery is low. */
unsigned int boot_reboot_or_poweroff(unsigned short mode, int check_batt)
{
    unsigned int base = is_model_101() ? 0xA4012EB0u : 0xA403F600u;

    *(volatile unsigned short *)(base + 52u) = mode;
    thunk_wdog_disable_a();
    TCC_Task_Sleep(10u);
    if ((check_batt && batt_is_low()) || (mode == 1u && boot_get_stage()))
        boot_power_off();
    TCT_Control_Interrupts((unsigned int)-1);
    return pmu_cmd_reset();
}

/* count down seconds and invoke reboot sequence boot_reboot_or_poweroff. */
unsigned int boot_countdown_reboot(unsigned char secs, unsigned short mode, int check_batt)
{
    console_printf("\r\n");
    while (secs != 0u) {
        console_printf("\rRestarting in %d  ", secs);
        secs--;
        TCC_Task_Sleep(100u);
    }
    console_printf("\rRestarting now.                           \r\n");
    return boot_reboot_or_poweroff(mode, check_batt);
}

void thunk_wait_on_key_reset(void) { boot_wait_on_key_reset(); }

void boot_fatal_error(unsigned int a, unsigned int b)
{
    console_printf("BOOT Error: %s \r\n", a);
    boot_fatal_error_hook(b);
    thunk_wait_on_key_reset();
}

/* 8-bit additive checksum over buf[0..len-1]. */
unsigned char sum8_checksum(const unsigned char *buf, unsigned short len)
{
    unsigned char sum = 0;
    unsigned int i;

    for (i = 0; (unsigned short)i < len; i++)
        sum = (unsigned char)(sum + buf[i]);
    return sum;
}

void thunk_console_puts(void *s) { console_puts(s); }

unsigned char console_has_data_u8(void)
{
    return (unsigned char)console_has_data();
}

/* tail-call thunk to console_write_byte. */
int thunk_console_write_byte(unsigned char arg)
{
    return console_write_byte(arg);
}

unsigned int xmodem_send_nak(void) { return thunk_console_write_byte(21); }

unsigned int xmodem_send_ack(void) { return thunk_console_write_byte(6); }

unsigned int xmodem_send_can(void) { return thunk_console_write_byte(24); }

unsigned char console_read_byte(void)
{
    unsigned char b;
    console_read_into(&b);
    return b;
}

/* read one byte from buffered serial RX or poll with timeout. */
int console_read_byte_timeout(unsigned char *out, unsigned int timeout_units)
{
    unsigned int start;
    unsigned int limit = timeout_units * 100u;

    if (g_serial_rx_rd != g_serial_rx_wr) {
        *out = g_serial_rx_data[g_serial_rx_rd++];
        return 1;
    }
    start = TMT_Retrieve_Clock();
    while (TMT_Retrieve_Clock() - start < limit) {
        if (console_has_data_u8()) {
            *out = console_read_byte();
            g_serial_rx_wr = 0u;
            g_serial_rx_rd = 0u;
            while (console_has_data_u8() && g_serial_rx_wr < sizeof(g_serial_rx_data))
                g_serial_rx_data[g_serial_rx_wr++] = console_read_byte();
            return 1;
        }
        TCC_Task_Sleep(1u);
    }
    return 0;
}

/* throw away received bytes until there are none left (5120 at most). */
unsigned int console_drain_input(void)
{
    unsigned char b;
    unsigned short i = 0;

    while (i < 5120u) {
        if (console_read_byte_timeout(&b, 0) == 0)
            break;
        i++;
    }
    return i;
}

/* receive a single XMODEM 128B or 1024B packet with checksum verification. */
signed short xmodem_recv_packet(unsigned char *dst, unsigned int avail, unsigned char exp_pkt, int (*abort_cb)(void))
{
    unsigned char tag, pkt_num, pkt_inv, csum;
    unsigned short pkt_len, i, retries;
    signed short rc;
    int got;

    if (avail < 1024u) {
        console_drain_input();
        return -3;
    }
    retries = 0u;
    rc = 0;
    while (rc == 0) {
        got = 0;
        while (!got) {
            if (abort_cb && abort_cb())
                return -5;
            got = console_read_byte_timeout(&tag, 10u);
            if (!got) {
                retries++;
                console_drain_input();
                xmodem_send_nak();
                if (retries == 5u) {
                    rc = -1;
                    goto out;
                }
            }
        }
        if (tag == 4u) {
            rc = 1;
            goto out;
        }
        if (tag != 1u && tag != 2u) {
            rc = -2;
            goto out;
        }
        pkt_len = (tag == 2u) ? 1024u : 128u;
        if (!console_read_byte_timeout(&pkt_num, 2u) || !console_read_byte_timeout(&pkt_inv, 2u)) {
            rc = -4;
            goto out;
        }
        if (pkt_num != (unsigned char)(~pkt_inv)) {
            rc = -2;
            goto out;
        }
        for (i = 0u; i < pkt_len; i++) {
            if (!console_read_byte_timeout(&dst[i], 2u)) {
                rc = -4;
                goto out;
            }
        }
        if (!console_read_byte_timeout(&csum, 2u)) {
            rc = -4;
            goto out;
        }
        if (csum != sum8_checksum(dst, pkt_len)) {
            rc = -2;
            goto out;
        }
        if (pkt_num == exp_pkt) {
            rc = (signed short)pkt_len;
        } else if (pkt_num == exp_pkt - 1) {
            xmodem_send_ack();
            retries = 0u;
        } else {
            rc = -2;
        }
    }
out:
    if (rc == 128 || (rc >= 0 && rc <= 1) || rc == 1024) {
        xmodem_send_ack();
    } else if (rc == -3) {
        console_drain_input();
    } else {
        console_drain_input();
        xmodem_send_nak();
    }
    return rc;
}

/* XMODEM receive loop reading 128/1024-byte packets. */
signed char xmodem_recv_stream(unsigned char *buf, int max_len, int *received, int (*abort_cb)(void))
{
    unsigned char *cur = buf;
    unsigned char pkt = 1u;
    signed short r;

    *received = 0;
    console_drain_input();
    xmodem_send_nak();
    for (;;) {
        if (abort_cb && abort_cb())
            goto aborted;
        r = xmodem_recv_packet(cur, max_len - *received, pkt, abort_cb);
        switch (r) {
        case -2:
        case -4:
            continue;
        case -3:
            return -3;
        case 128:
            cur += 128;
            *received += 128;
            break;
        case 1024:
            cur += 1024;
            *received += 1024;
            break;
        case 1:
            goto done;
        default:
            console_drain_input();
            xmodem_send_can();
            xmodem_send_can();
            return (signed char)r;
        }
        pkt = (unsigned char)(pkt + 1u);
    }
done:
    return 0;
aborted:
    return -5;
}

/* give the console port larger buffers and throw away what it has received. */
void console_reset_and_flush(void)
{
    unsigned char ch;
    unsigned int cfg[8];

    serial_get_config(console_get_port(), cfg);
    cfg[1] = 0x414u;
    cfg[0] = 0x414u;
    serial_set_config(console_get_port(), cfg);
    while (console_has_data())
        console_read_into(&ch);
}

void boot_before_jump_hook(void) {}

void boot_save_load_time(void)
{
    unsigned int t = nu_elapsed_ticks();
    unsigned int *base = (unsigned int *)(is_model_101() ? 0xA4012EB0u : 0xA403F600u);
    *(volatile unsigned int *)((unsigned char *)base + 0x64) = t;
}
