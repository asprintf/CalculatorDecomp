#ifndef SERIAL_FLASH_H
#define SERIAL_FLASH_H

/* Serial Flash Controller driver (16): FIFO transfers and commands. */

struct SerialFlashCtx;
struct SerialWrap;

struct UartLineCfg {
    unsigned int a1;
    unsigned char a2_0;
    unsigned char a2_1;
    unsigned char a2_2;
    unsigned char a2_3;
    unsigned int a3;
    unsigned char a4_0;
    unsigned char a4_1;
    unsigned char a4_2;
    unsigned char a4_3;
    unsigned char a5_0;
    unsigned char a5_1;
    unsigned char a5_2;
    unsigned char a5_3;
};

void uart_set_loopback_en(struct SerialFlashCtx *ctx, int en);
unsigned int serial_status_bit1(struct SerialWrap *s);
unsigned int serial_status_bit0(struct SerialWrap *s);
unsigned int serial_reg9_bit0(struct SerialWrap *s);
void uart_trigger_reg10_bit8(struct SerialFlashCtx *ctx);
int uart_reset_after_loopback(void *ctx);
int uart_wait_reg9_bit0(struct SerialFlashCtx *ctx, unsigned int ms);
int uart_configure_line_fifo(unsigned int *ctx, struct UartLineCfg cfg, unsigned int wait_flag);
int uart_configure_and_read_28(unsigned int *ctx, struct UartLineCfg cfg, unsigned int wait_flag);
int uart_wait_tx_ready(void *ctx);
int uart_write_words_fifo(unsigned int *ctx, struct UartLineCfg cfg, unsigned int *buf, unsigned int count, unsigned int flag);
int uart_wait_rx_ready(void *ctx);
int uart_read_words_fifo(unsigned int *ctx, struct UartLineCfg cfg, unsigned int *buf, unsigned int count, unsigned int flag);

#endif /* SERIAL_FLASH_H */
