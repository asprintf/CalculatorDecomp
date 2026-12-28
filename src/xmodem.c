/* CFLAGS: -Os */
/* Boot reboot countdown and XMODEM-1K/CRC receiver (0x0000F2C4..0x0000F708). */

#include "libc.h"
#include "vic.h"
#include "nucleus/nucleus.h"
#include "drv.h"
#include "rom_misc.h"

extern volatile unsigned int __stack_chk_guard;
extern unsigned char g_serial_rx_buf[];
extern const char g_boot_100_msg[];
extern const char g_boot_f3a0_msg[];

unsigned int boot_reboot_or_poweroff(unsigned short mode, int check_batt);
int serial_rx_read_byte_timeout(unsigned char *out, unsigned int timeout_units);
unsigned int boot_countdown_reboot(unsigned char secs, unsigned short mode, int check_batt);
unsigned int poll_f43c_5120(void);
signed char xmodem_recv_stream(unsigned char *buf, int max_len, int *received, int (*abort_cb)(void));
signed short xmodem_recv_packet(unsigned char *dst, unsigned int avail, unsigned char exp_pkt, int (*abort_cb)(void));

/* 0x0000F2C4: record boot mode, check battery/off condition, disable IRQs, call drv15. */
unsigned int boot_reboot_or_poweroff(unsigned short mode, int check_batt)
{
    unsigned int base = is_model_101() ? 0xA4012EB0u : 0xA403F600u;

    *(volatile unsigned short *)(base + 52u) = mode;
    thunk_wdog_disable_a();
    TCC_Task_Sleep(10u);
    if ((check_batt && batt_is_low()) || (mode == 1u && stub_zero_df6c()))
        boot_power_off();
    TCT_Control_Interrupts((unsigned int)-1);
    return drv15_cmd_40d_409();
}

/* 0x0000F43C: read one byte from buffered serial RX or poll with timeout. */
int serial_rx_read_byte_timeout(unsigned char *out, unsigned int timeout_units)
{
    unsigned short *hdr = (unsigned short *)g_serial_rx_buf;
    unsigned char *buf = (unsigned char *)g_serial_rx_buf + 4;
    unsigned int start;
    unsigned int limit = timeout_units * 100u;

    if (hdr[0] != hdr[1]) {
        *out = buf[hdr[0]];
        hdr[0] = (unsigned short)(hdr[0] + 1u);
        return 1;
    }
    start = TMT_Retrieve_Clock();
    while ((TMT_Retrieve_Clock() - start) < limit) {
        if (!serial_rx_has_data_u8()) {
            TCC_Task_Sleep(1u);
            continue;
        }
        *out = serial_rx_read_byte();
        hdr[0] = 0u;
        hdr[1] = 0u;
        while (serial_rx_has_data_u8() && hdr[1] < 0x410u) {
            unsigned short n = hdr[1];
            buf[n] = serial_rx_read_byte();
            hdr[1] = (unsigned short)(n + 1u);
        }
        return 1;
    }
    return 0;
}

/* 0x0000F338: count down seconds and invoke reboot sequence boot_reboot_or_poweroff. */
unsigned int boot_countdown_reboot(unsigned char secs, unsigned short mode, int check_batt)
{
    console_printf(g_boot_100_msg);
    while (secs != 0u) {
        console_printf("\rRestarting in %d  ", secs);
        secs--;
        TCC_Task_Sleep(100u);
    }
    console_printf("\rRestarting now.                           \r\n");
    return boot_reboot_or_poweroff(mode, check_batt);
}

/* 0x0000F510: poll 0xF43C up to 5120 times until it returns 0. */
unsigned int poll_f43c_5120(void)
{
    unsigned char b;
    unsigned short i = 0;

    while (i < 5120u) {
        if (serial_rx_read_byte_timeout(&b, 0) == 0)
            break;
        i++;
    }
    return i;
}

/* 0x0000F708: XMODEM receive loop reading 128/1024-byte packets. */
signed char xmodem_recv_stream(unsigned char *buf, int max_len, int *received, int (*abort_cb)(void))
{
    unsigned char *cur = buf;
    unsigned char pkt = 1u;
    signed short r;

    *received = 0;
    poll_f43c_5120();
    xmodem_send_nak();
    for (;;) {
        if (abort_cb && abort_cb())
            return -5;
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
            return 0;
        default:
            poll_f43c_5120();
            xmodem_send_can();
            xmodem_send_can();
            return (signed char)r;
        }
        pkt = (unsigned char)(pkt + 1u);
    }
}

/* 0x0000F548: receive a single XMODEM 128B or 1024B packet with checksum verification. */
signed short xmodem_recv_packet(unsigned char *dst, unsigned int avail, unsigned char exp_pkt, int (*abort_cb)(void))
{
    unsigned char tag, pkt_num, pkt_inv, csum;
    unsigned short pkt_len, i, retries;
    signed short rc;

    if (avail < 1024u) {
        poll_f43c_5120();
        return -3;
    }
    retries = 0u;
    for (;;) {
        for (;;) {
            if (abort_cb && abort_cb()) {
                rc = -5;
                goto ret;
            }
            if (serial_rx_read_byte_timeout(&tag, 10) == 0) {
                retries++;
                poll_f43c_5120();
                xmodem_send_nak();
                if (retries == 5u) {
                    rc = -1;
                    goto out;
                }
            } else {
                break;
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
        if (!serial_rx_read_byte_timeout(&pkt_num, 2u) || !serial_rx_read_byte_timeout(&pkt_inv, 2u)) {
            rc = -4;
            goto out;
        }
        if (pkt_num != (unsigned char)(~pkt_inv)) {
            rc = -2;
            goto out;
        }
        for (i = 0u; i < pkt_len; i++) {
            if (!serial_rx_read_byte_timeout(&dst[i], 2u)) {
                rc = -4;
                goto out;
            }
        }
        if (!serial_rx_read_byte_timeout(&csum, 2u)) {
            rc = -4;
            goto out;
        }
        if (csum != sum8_checksum(dst, pkt_len)) {
            rc = -2;
            goto out;
        }
        if (pkt_num == exp_pkt) {
            rc = (signed short)pkt_len;
            goto out;
        }
        if (pkt_num == exp_pkt - 1) {
            xmodem_send_ack();
            retries = 0u;
            continue;
        }
        rc = -2;
        goto out;
    }
out:
    if (rc == 128 || (rc >= 0 && rc <= 1) || rc == 1024) {
        xmodem_send_ack();
    } else if (rc == -3) {
        poll_f43c_5120();
    } else {
        poll_f43c_5120();
        xmodem_send_nak();
    }
ret:
    return rc;
}

