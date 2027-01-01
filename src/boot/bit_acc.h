#ifndef BIT_ACC_H
#define BIT_ACC_H

/* Bit accumulator and 16-bit stream codec. */

struct BitAcc;
struct FwImgHdr;

void bit_encode_stream(struct FwImgHdr *hdr, unsigned short pct_start, unsigned short pct_end, void (*progress_cb)(unsigned short));
void bit_acc_flush_u16(struct BitAcc *s);
void bit_acc_feed_byte(struct BitAcc *s, unsigned char byte);
void bit_acc_push_f0f0(struct BitAcc *s, unsigned int byte);

#endif /* BIT_ACC_H */
