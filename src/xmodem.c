/* CFLAGS: -Os -fno-strict-aliasing -fno-tree-dominator-opts */
/* Boot reboot countdown and XMODEM-1K/CRC receiver (0x0000F2C4..0x0000F708). */

#include "libc.h"

extern volatile unsigned int __stack_chk_guard;
extern unsigned char g_rx_buf_d4e4[];
extern const char g_boot_100_msg[];
extern const char g_boot_f3a0_msg[];
extern void __stack_chk_fail(void) __attribute__((noreturn));
extern void console_printf(const char *fmt, ...);
extern void nu_sleep_task(unsigned int ticks);
extern int rtos_control_interrupts(int mode);
extern unsigned int get_flag_a402a72c(void);
extern int drv7_cmd_3ed_check(unsigned char flag);
extern void drv7_cmd_3ec_read(unsigned char flag, void *p);
extern void drv7_cmd_3ea_write_str(unsigned char flag, void *p);
extern unsigned short crc16_ccitt_update(unsigned short crc, unsigned char byte);
extern int drv18_cmd_3e9(unsigned int a, void *ptr);
extern int wdog_disable(void);
extern void vic_clear_all_irqs(void);
extern int call_8194_flag(unsigned char *out);
extern void call_825c_flag(unsigned char ch);

unsigned int boot_reboot_or_poweroff(unsigned short mode, int check_batt);
int serial_rx_read_byte_timeout(unsigned char *out, unsigned int timeout_units);
unsigned int boot_countdown_reboot(unsigned char secs, unsigned short mode, int check_batt);
unsigned int poll_f43c_5120(void);
signed char xmodem_recv_stream(unsigned char *buf, int max_len, int *received, int (*abort_cb)(void));
int xmodem_recv_packet(unsigned char *dst, unsigned int avail, unsigned char exp_pkt, int (*abort_cb)(void));

/* 0x0000F2C4: record boot mode, check battery/off condition, disable IRQs, call drv15. */
unsigned int boot_reboot_or_poweroff(unsigned short mode, int check_batt)
{
    unsigned int base = is_model_101() ? 0xA4012EB0u : 0xA403F600u;

    *(volatile unsigned short *)(base + 52u) = mode;
    thunk_13138_a();
    nu_sleep_task(10u);
    if ((check_batt && batt_is_low()) || (mode == 1u && stub_zero_df6c()))
        boot_power_off();
    return drv15_cmd_40d_409(rtos_control_interrupts((unsigned int)-1));
}

/* 0x0000F43C: read one byte from buffered serial RX or poll with timeout. */
int serial_rx_read_byte_timeout(unsigned char *out, unsigned int timeout_units)
{
    unsigned short *hdr = (unsigned short *)g_rx_buf_d4e4;
    unsigned char *buf = (unsigned char *)g_rx_buf_d4e4 + 4;
    unsigned int start;
    unsigned int limit = timeout_units * 100u;

    if (hdr[0] != hdr[1]) {
        *out = buf[hdr[0]];
        hdr[0] = (unsigned short)(hdr[0] + 1u);
        return 1;
    }
    start = rtos_get_clock();
    while ((rtos_get_clock() - start) < limit) {
        if (!call_8184_u8()) {
            nu_sleep_task(1u);
            continue;
        }
        *out = call_81e0_u8();
        hdr[0] = 0u;
        hdr[1] = 0u;
        while (call_8184_u8() && hdr[1] < 0x410u) {
            unsigned short n = hdr[1];
            buf[n] = call_81e0_u8();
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
        nu_sleep_task(100u);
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
    call_f40c_21();
    for (;;) {
        if (abort_cb && abort_cb())
            return -5;
        r = (signed short)xmodem_recv_packet(cur, max_len - *received, pkt, abort_cb);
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
            call_f40c_24();
            call_f40c_24();
            return (signed char)r;
        }
        pkt = (unsigned char)(pkt + 1u);
    }
}

/* 0x0000F548: receive a single XMODEM 128B or 1024B packet with checksum verification. */
int xmodem_recv_packet(unsigned char *dst, unsigned int avail, unsigned char exp_pkt, int (*abort_cb)(void))
{
    unsigned char hdr[4];
    unsigned short pkt_len, i;
    signed short rc;

    if (avail < 1024u) {
        poll_f43c_5120();
        return -3;
    }
    for (;;) {
        int retries = 0;
        for (;;) {
            if (abort_cb && abort_cb())
                return -5;
            if (serial_rx_read_byte_timeout(&hdr[3], 10u) != 0)
                break;
            retries++;
            poll_f43c_5120();
            call_f40c_21();
            if (retries == 5) {
                rc = -1;
                goto err_out;
            }
        }
        if (hdr[3] == 4u) {
            call_f40c_6();
            return 1;
        }
        if (hdr[3] != 1u && hdr[3] != 2u) {
            rc = -2;
            goto err_out;
        }
        pkt_len = (hdr[3] == 2u) ? 1024u : 128u;
        if (!serial_rx_read_byte_timeout(&hdr[2], 2u) || !serial_rx_read_byte_timeout(&hdr[1], 2u)) {
            rc = -4;
            goto err_out;
        }
        if (hdr[2] != (unsigned char)(~hdr[1])) {
            rc = -2;
            goto err_out;
        }
        for (i = 0u; i < pkt_len; i++) {
            if (!serial_rx_read_byte_timeout(&dst[i], 2u)) {
                rc = -4;
                goto err_out;
            }
        }
        if (!serial_rx_read_byte_timeout(&hdr[0], 2u)) {
            rc = -4;
            goto err_out;
        }
        if (hdr[0] != sum8_checksum(dst, pkt_len)) {
            rc = -2;
            goto err_out;
        }
        if (hdr[2] == exp_pkt) {
            call_f40c_6();
            return (signed short)pkt_len;
        }
        if (hdr[2] == (unsigned char)(exp_pkt - 1u)) {
            call_f40c_6();
            continue;
        }
        rc = -2;
        goto err_out;
    }
err_out:
    poll_f43c_5120();
    if (rc != -3)
        call_f40c_21();
    return rc;
}

