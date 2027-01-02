#ifndef SERIAL_H
#define SERIAL_H

/* Serial port driver (7): commands and ring buffers. */

/* Byte queue between the serial driver and its interrupt handler. */
struct RingBuf {
    unsigned int lock[2];           /* for TCT_Protect */
    unsigned char *data;
    unsigned int size;
    unsigned int read_pos;
    unsigned int write_pos;
    unsigned int count;             /* bytes stored */
};

/* Private data of one serial port. */
struct SerialPriv {
    volatile unsigned int *regs;    /* +0x00: UART_* word indexes, see uart.h */
    unsigned int irq;               /* +0x04 */
    unsigned int tx_sema[10];       /* +0x08: held while a buffer is sent */
    unsigned int parity_errors;     /* +0x30 */
    unsigned int framing_errors;    /* +0x34 */
    unsigned int overruns;          /* +0x38 */
    unsigned int rx_dropped;        /* +0x3C: bytes lost because rx was full */
    unsigned int stat_40;           /* +0x40: only ever cleared */
    struct RingBuf rx;              /* +0x44 */
    struct RingBuf tx;              /* +0x60 */
    unsigned int tx_size;           /* +0x7C */
    unsigned int rx_size;           /* +0x80 */
    unsigned int line_84;           /* +0x84: line_84, word_len and line_94 together make up UART_LCRH */
    unsigned int field_88;          /* +0x88 */
    unsigned int baud;              /* +0x8C */
    unsigned int word_len;          /* +0x90 */
    unsigned int line_94;           /* +0x94 */
    unsigned int cr_bits;           /* +0x98: the boot loader adds these to UART_CR */
    unsigned int saved_ibrd;        /* +0x9C: registers kept by uart_save_regs */
    unsigned int saved_fbrd;        /* +0xA0 */
    unsigned int saved_lcrh;        /* +0xA4 */
    unsigned int saved_cr;          /* +0xA8 */
};

int RingBuf_Pop(struct RingBuf *rb, unsigned char *out);
int RingBuf_Push(struct RingBuf *rb, unsigned char byte);
int RingBuf_Status(struct RingBuf *rb);
int RingBuf_Init(struct RingBuf *rb, unsigned char *data, unsigned int size);

#endif /* SERIAL_H */
