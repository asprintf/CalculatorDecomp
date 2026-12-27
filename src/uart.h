#ifndef UART_H
#define UART_H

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
struct UartCtx;

int uart_configure_and_read_28(unsigned int *ctx, struct UartLineCfg cfg, unsigned int wait_flag);
int uart_configure_line_fifo(unsigned int *ctx, struct UartLineCfg cfg, unsigned int wait_flag);
void uart_hisr_handler(void);
int uart_read_words_fifo(unsigned int *ctx, struct UartLineCfg cfg, unsigned int *buf, unsigned int count, unsigned int flag);
int uart_reset_after_loopback(void *ctx);
void uart_save_regs(struct UartCtx *u);
int uart_tx_task(unsigned char *ctx);
int uart_tx_write_buf(unsigned int *ctx, const unsigned char *buf, unsigned int len);
int uart_write_words_fifo(unsigned int *ctx, struct UartLineCfg cfg, unsigned int *buf, unsigned int count, unsigned int flag);

#endif /* UART_H */
