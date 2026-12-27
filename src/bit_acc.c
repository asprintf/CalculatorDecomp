/* CFLAGS: -Os -fschedule-insns -fno-strict-aliasing */
/* Bit accumulator / 16-bit stream codec (0x0000EF94..0x0000F0F0). */

#include "rom_misc.h"

extern unsigned int g_enc_cnt_d4dc[];

struct BitAcc {
    unsigned int hdr;          /* +0x00 */
    unsigned int pushed;       /* +0x04 */
    unsigned short lut[64];    /* +0x08..+0x87 */
    unsigned short *out;       /* +0x88 */
    unsigned int full;         /* +0x8C */
    unsigned int phase;        /* +0x90 */
    unsigned int bcnt;         /* +0x94 */
    unsigned short idx;        /* +0x98 */
    unsigned short bits;       /* +0x9A */
    unsigned int acc;          /* +0x9C */
};

/* 0x0000EF94: flush bit accumulator in state struct into u16 output stream. */
void bit_acc_flush_u16(struct BitAcc *s)
{
    while (((((s->acc >> (s->bits - 1u)) ^ 1u) & 1u) && s->bits > 6u) || s->bits > 16u) {
        if ((((s->acc >> (s->bits - 1u)) ^ 1u) & 1u) && s->bits > 6u) {
            unsigned int nbits = (unsigned char)(s->bits - 7u);
            unsigned int idx = (s->acc >> nbits) & 0x3Fu;
            s->bits = (unsigned short)(s->bits - 7u);
            *s->out++ = s->lut[idx];
        } else if (s->bits > 16u) {
            unsigned int nbits = (unsigned char)(s->bits - 17u);
            unsigned short val = (unsigned short)(s->acc >> nbits);
            unsigned short swapped = (unsigned short)((val >> 8) | (val << 8));
            s->bits = (unsigned short)(s->bits - 17u);
            *s->out++ = swapped;
        }
    }
}

/* 0x0000F048: feed one byte into 4-byte header then 64-entry u16 block buffer. */
void bit_acc_feed_byte(struct BitAcc *s, unsigned char byte)
{
    if (s->phase != 0u) {
        unsigned short *slot = &s->lut[s->idx];
        *slot = (unsigned short)((*slot << 8) + byte);
        s->bcnt++;
        if (s->bcnt == 2u) {
            unsigned short v = *slot;
            *slot = (unsigned short)((v >> 8) | (v << 8));
            s->bcnt = 0u;
            s->idx++;
            if (s->idx == 64u)
                s->full = 1u;
        }
    } else {
        s->hdr = (s->hdr << 8) + byte;
        s->bcnt++;
        if (s->bcnt == 4u) {
            s->bcnt = 0u;
            s->phase = 1u;
        }
    }
}

/* 0x0000F0F0: push byte into bit accumulator struct and flush via 0xEF94. */
void bit_acc_push_f0f0(struct BitAcc *s, unsigned int byte)
{
    s->bits = (unsigned short)(s->bits + 8u);
    s->acc = (s->acc << 8) + byte;
    s->pushed++;
    bit_acc_flush_u16(s);
}

/* 0x0000E7C0: compress/encode stream using bit_acc_feed_byte + bit_acc_push_f0f0 with progress cb. */
void bit_encode_stream(unsigned int *ctx, unsigned int pct_start, unsigned int pct_end,
                  void (*progress_cb)(unsigned short))
{
    unsigned char state[160];
    const unsigned char *p = (const unsigned char *)ctx[2];
    const unsigned char *end = p + ctx[3];

    zero_160_set_88(state, ctx[8]);
    while (*(const unsigned int *)(state + 140) == 0u) {
        bit_acc_feed_byte(state, *p++);
        g_enc_cnt_d4dc[0]++;
    }
    while (p < end) {
        bit_acc_push_f0f0(state, *p++);
        if (progress_cb) {
            g_enc_cnt_d4dc[1]++;
            g_enc_cnt_d4dc[0]++;
            if (g_enc_cnt_d4dc[1] > 16384u) {
                unsigned int pct = pct_start + (g_enc_cnt_d4dc[0] * (pct_end - pct_start)) / ctx[3];
                progress_cb((unsigned short)pct);
                g_enc_cnt_d4dc[1] = 0u;
            }
        }
    }
    nop_f120();
    ctx[4] = *(const unsigned int *)state;
    if (progress_cb)
        progress_cb((unsigned short)pct_end);
}
