/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Serial port driver (7): commands and ring buffers. */

#include "serial.h"
#include "boot_info.h"
#include "console.h"
#include "model.h"
#include "nucleus/nucleus.h"
#include "serial_client.h"
#include "uart.h"

/* UART/serial driver ioctl dispatcher (cmds 1, 7, 100..103, 1001..1006). */
struct SerialGlobalState {
    unsigned char err;       /* +0x00: g_uart_err */
    unsigned char pad[3];
    unsigned int rx_buf;     /* +0x04: g_uart_rx_buf */
    unsigned int tx_buf;     /* +0x08: g_uart_tx_buf */
};

extern struct SerialGlobalState g_uart_err;

void serial_drv_ioctl(unsigned int *drv, unsigned int *req)
{
    unsigned int wrap = drv[7];
    unsigned int *ctx = *(unsigned int **)(wrap + 76);
    unsigned int pool;
    unsigned int base;
    unsigned int flag;

    g_uart_err.err = 0u;
    req[2] = 0u;
    req[6] = (unsigned int)&g_uart_err.err;

    switch ((int)req[0]) {
    case 100:
    case 101:
        break;
    case 1:
        if (*(unsigned int *)(wrap + 12) != 0u)
            break;
        pool = req[7];
        DMC_Allocate_Memory(pool, &g_uart_err.rx_buf, ctx[31], 0u);
        if (g_uart_err.rx_buf == 0u) {
            g_uart_err.err = 3u;
        } else {
            DMC_Allocate_Memory(pool, &g_uart_err.tx_buf, ctx[32], 0u);
            if (g_uart_err.tx_buf == 0u) {
                g_uart_err.err = 3u;
            } else {
                if (RingBuf_Init(ctx + 24, g_uart_err.rx_buf, ctx[31]) != 0)
                    g_uart_err.err = 3u;
                if (RingBuf_Init(ctx + 17, g_uart_err.tx_buf, ctx[32]) != 0)
                    g_uart_err.err = 3u;
                clear_stats_48_64(ctx);
                if (uart_slot_init_irq(*(unsigned char *)(wrap + 104), ctx[1]) != 0)
                    g_uart_err.err = 1u;
                if (uart_tx_task(ctx) != 0)
                    g_uart_err.err = 4u;
                base = is_model_101() ? 0xA4012EB0u : 0xA403F600u;
                flag = *(unsigned int *)(base + 104u);
                if (flag == 1u) {
                    console_set_port(1);
                } else {
                    console_set_port(0);
                    flag = 0u;
                }
                if (*(unsigned int *)(wrap + 104) != flag)
                    break;
                *(unsigned int *)(wrap + 12) = 1u;
                if (*(unsigned int *)(wrap + 80) != 0u)
                    boot_print_banner_info();
                console_puts_if_enabled(wrap, "\r\nBeginning driver initialization...\r\n");
            }
        }
        break;
    case 7:
        if (*(unsigned int *)(wrap + 12) != 0u) {
            while (uart_has_60((unsigned char *)ctx) == 0)
                ;
            if (g_uart_err.rx_buf != 0u) {
                DMC_Deallocate_Memory((void *)g_uart_err.rx_buf);
                g_uart_err.rx_buf = 0u;
            }
            if (g_uart_err.tx_buf != 0u) {
                DMC_Deallocate_Memory((void *)g_uart_err.tx_buf);
                g_uart_err.tx_buf = 0u;
            }
            uart_unlock_8778((unsigned char *)ctx);
        }
        break;
    case 103:
        req[3] = ((*(unsigned int *)(ctx[0] + 24u) & 8u) != 0u) ? 2u : 0u;
        break;
    /* The shared "err = 5" tail stays in case 1002 only with this mix of break styles. */
    case 1002:
        if (req[9] != 0u) {
            if (uart_write_str(ctx, (const char *)req[9]) != 0)
                g_uart_err.err = 5u;
        }
        break;
    case 1001:
        if (req[9] == 0u || req[7] == 0u)
            break;
        if (thunk_uart_tx_write_buf(ctx, (const void *)req[9], req[7]) != 0)
            g_uart_err.err = 5u;
        break;
    case 1003:
        if (req[9] != 0u) {
            if (uart_write_byte(ctx, *(const unsigned char *)req[9]) == 0)
                break;
            g_uart_err.err = 5u;
        }
        break;
    case 1004:
        if (req[9] == 0u) {
            g_uart_err.err = 7u;
            break;
        }
        if (thunk_ringbuf_pop_add68(ctx, req[9]) != 0)
            g_uart_err.err = 6u;
        break;
    case 1005:
        if (uart_not_has_44((unsigned char *)ctx) == 0)
            g_uart_err.err = 8u;
        break;
    case 1006:
        clear_stats_48_64(ctx);
        break;
    default:
        g_uart_err.err = 1u;
        req[2] = (unsigned int)-6;
        return;
    }

    if (g_uart_err.err != 0u)
        req[2] = (unsigned int)-1;
}

/* pop one byte from ring buffer under TCT_Protect. */
int RingBuf_Pop(unsigned int *rb, unsigned char *out)
{
    int rc;

    TCT_Protect(rb);
    if ((int)rb[6] > 0) {
        rc = 0;
        *out = ((const unsigned char *)rb[2])[rb[4]];
        rb[4] = (rb[4] + 1u) % rb[3];
        rb[6]--;
    } else {
        rc = -51;
    }
    TCT_Unprotect();
    return rc;
}

/* push one byte into ring buffer under TCT_Protect. */
int RingBuf_Push(unsigned int *rb, unsigned char byte)
{
    int rc;

    TCT_Protect(rb);
    if (rb[6] < rb[3]) {
        rc = 0;
        ((unsigned char *)rb[2])[rb[5]] = byte;
        rb[5] = (rb[5] + 1u) % rb[3];
        rb[6]++;
    } else {
        rc = -51;
    }
    TCT_Unprotect();
    return rc;
}

/* compare lock-protected counters at +0x0C and +0x18. */
int nu_cmp_counts_7f3c(unsigned int *obj)
{
    unsigned int a, b;
    int res = 0;

    TCT_Protect(obj);
    b = obj[6];
    a = obj[3];
    if (b == a)
        res = 2;
    else if (b != 0)
        res = 1;
    TCT_Unprotect();
    return res;
}

/* configure object buffer/size under Nucleus protection lock. */
int RingBuf_Init(unsigned int *obj, unsigned int a2, unsigned int a3)
{
    if (!a2 || !a3)
        return -11;
    TCT_Protect(obj);
    obj[2] = a2;
    obj[3] = a3;
    obj[4] = 0;
    obj[5] = 0;
    obj[6] = 0;
    TCT_Unprotect();
    return 0;
}
