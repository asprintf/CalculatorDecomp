#ifndef SERIAL_H
#define SERIAL_H

/* Serial port driver (7): commands and ring buffers. */

int RingBuf_Pop(unsigned int *rb, unsigned char *out);
int RingBuf_Push(unsigned int *rb, unsigned char byte);
int nu_cmp_counts_7f3c(unsigned int *obj);
int RingBuf_Init(unsigned int *obj, unsigned int a2, unsigned int a3);

#endif /* SERIAL_H */
