/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Serial port driver (7): commands and ring buffers. */

#include "serial.h"
#include "drv.h"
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
    unsigned char *tx_buf;   /* +0x04: g_uart_tx_buf */
    unsigned char *rx_buf;   /* +0x08: g_uart_rx_buf */
};

extern struct SerialGlobalState g_uart_err;

void serial_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv = (struct Driver *)nu->info;
    struct SerialPriv *uart = (struct SerialPriv *)drv->priv;
    void *pool;
    unsigned int flag;

    g_uart_err.err = 0u;
    req->status = 0;
    req->arg2 = (unsigned int)&g_uart_err.err;

    switch ((int)req->cmd) {
    case 100:
    case 101:
        break;
    case 1:
        if (drv->registered != 0u)
            break;
        pool = (void *)req->len;
        DMC_Allocate_Memory(pool, (void **)&g_uart_err.tx_buf, uart->tx_size, 0u);
        if (g_uart_err.tx_buf == 0) {
            g_uart_err.err = 3u;
        } else {
            DMC_Allocate_Memory(pool, (void **)&g_uart_err.rx_buf, uart->rx_size, 0u);
            if (g_uart_err.rx_buf == 0) {
                g_uart_err.err = 3u;
            } else {
                if (RingBuf_Init(&uart->tx, g_uart_err.tx_buf, uart->tx_size) != 0)
                    g_uart_err.err = 3u;
                if (RingBuf_Init(&uart->rx, g_uart_err.rx_buf, uart->rx_size) != 0)
                    g_uart_err.err = 3u;
                uart_clear_stats(uart);
                if (uart_slot_init_irq((unsigned char)drv->sub_id, uart->irq) != 0)
                    g_uart_err.err = 1u;
                if (uart_init(uart) != 0)
                    g_uart_err.err = 4u;
                flag = BOOT_INFO->console_port;
                if (flag == 1u) {
                    console_set_port(1);
                } else {
                    console_set_port(0);
                    flag = 0u;
                }
                if (drv->sub_id != flag)
                    break;
                drv->registered = 1u;
                if (drv->verbose != 0u)
                    boot_print_banner_info();
                console_puts_if_enabled(drv, "\r\nBeginning driver initialization...\r\n");
            }
        }
        break;
    case 7:
        if (drv->registered != 0u) {
            while (uart_tx_empty(uart) == 0)
                ;
            if (g_uart_err.tx_buf != 0u) {
                DMC_Deallocate_Memory((void *)g_uart_err.tx_buf);
                g_uart_err.tx_buf = 0u;
            }
            if (g_uart_err.rx_buf != 0u) {
                DMC_Deallocate_Memory((void *)g_uart_err.rx_buf);
                g_uart_err.rx_buf = 0u;
            }
            uart_deinit(uart);
        }
        break;
    case 103:
        req->arg0 = ((uart->regs[UART_FR] & UART_FR_BUSY) != 0u) ? 2u : 0u;
        break;
    /* The shared "err = 5" tail stays in case 1002 only with this mix of break styles. */
    case 1002:
        if (req->buf) {
            if (uart_write_str(uart, (const char *)req->buf) != 0)
                g_uart_err.err = 5u;
        }
        break;
    case 1001:
        if (!req->buf || req->len == 0u)
            break;
        if (uart_write_buf(uart, (const void *)req->buf, req->len) != 0)
            g_uart_err.err = 5u;
        break;
    case 1003:
        if (req->buf) {
            if (uart_write_byte(uart, *(const unsigned char *)req->buf) == 0)
                break;
            g_uart_err.err = 5u;
        }
        break;
    case 1004:
        if (!req->buf) {
            g_uart_err.err = 7u;
            break;
        }
        if (uart_read_byte(uart, req->buf) != 0)
            g_uart_err.err = 6u;
        break;
    case 1005:
        if (uart_rx_has_data(uart) == 0)
            g_uart_err.err = 8u;
        break;
    case 1006:
        uart_clear_stats(uart);
        break;
    default:
        g_uart_err.err = 1u;
        req->status = -6;
        return;
    }

    if (g_uart_err.err != 0u)
        req->status = -1;
}

/* pop one byte from ring buffer under TCT_Protect. */
int RingBuf_Pop(struct RingBuf *rb, unsigned char *out)
{
    int rc;

    TCT_Protect(rb->lock);
    if ((int)rb->count > 0) {
        rc = 0;
        *out = rb->data[rb->read_pos];
        rb->read_pos = (rb->read_pos + 1u) % rb->size;
        rb->count--;
    } else {
        rc = -51;
    }
    TCT_Unprotect();
    return rc;
}

/* push one byte into ring buffer under TCT_Protect. */
int RingBuf_Push(struct RingBuf *rb, unsigned char byte)
{
    int rc;

    TCT_Protect(rb->lock);
    if (rb->count < rb->size) {
        rc = 0;
        rb->data[rb->write_pos] = byte;
        rb->write_pos = (rb->write_pos + 1u) % rb->size;
        rb->count++;
    } else {
        rc = -51;
    }
    TCT_Unprotect();
    return rc;
}

/* return 0 if the buffer is empty, 1 if it holds data, 2 if it is full. */
int RingBuf_Status(struct RingBuf *rb)
{
    unsigned int a, b;
    int res = 0;

    TCT_Protect(rb->lock);
    b = rb->count;
    a = rb->size;
    if (b == a)
        res = 2;
    else if (b != 0)
        res = 1;
    TCT_Unprotect();
    return res;
}

/* set the storage of a ring buffer and empty it. */
int RingBuf_Init(struct RingBuf *rb, unsigned char *data, unsigned int size)
{
    if (!data || !size)
        return -11;
    TCT_Protect(rb->lock);
    rb->data = data;
    rb->size = size;
    rb->read_pos = 0;
    rb->write_pos = 0;
    rb->count = 0;
    TCT_Unprotect();
    return 0;
}
