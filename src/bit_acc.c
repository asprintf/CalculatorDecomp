/* CFLAGS: -Os */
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
    volatile struct BitAcc *r = s;      /* the ROM re-reads bits and acc on every use */
    unsigned char top_clear;
    unsigned short n;
    unsigned int idx;
    unsigned char shift;
    unsigned short val;
    int top;

    top = r->bits - 1;
    top_clear = ((r->acc >> top) ^ 1) & 1;
    while ((top_clear && r->bits > 6) || r->bits > 16) {
        if (top_clear && (n = r->bits) > 6) {
            /* 0 + 6-bit index: table entry */
            shift = n - 7;
            idx = (r->acc >> shift) & 0x3F;
            s->bits = n - 7;
            *s->out++ = s->lut[idx];
        } else if ((n = r->bits) > 16) {
            /* 1 + 16-bit literal, stored byte-swapped */
            shift = n - 17;
            val = r->acc >> shift;
            s->bits = n - 17;
            *s->out++ = (unsigned short)((val >> 8) | (val << 8));
        }
        top = r->bits - 1;
        top_clear = ((r->acc >> top) ^ 1) & 1;
    }
}

/* 0x0000F048: feed one byte into 4-byte header then 64-entry u16 block buffer. */
void bit_acc_feed_byte(struct BitAcc *s, unsigned char byte)
{
    if (s->phase != 0u) {
        s->lut[s->idx] <<= 8;
        s->lut[s->idx] += byte;
        if (++s->bcnt == 2u) {
            s->lut[s->idx] = (unsigned short)((s->lut[s->idx] >> 8) | (s->lut[s->idx] << 8));
            s->bcnt = 0u;
            s->idx++;
            if (s->idx == 64u)
                s->full = 1u;
        }
    } else {
        s->hdr = (s->hdr << 8) + byte;
        if (++s->bcnt == 4u) {
            s->phase = 1u;
            s->bcnt = 0u;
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

struct EncCtx {
    unsigned int pad0[2];      /* +0x00..0x07 */
    unsigned int src;          /* +0x08 */
    unsigned int len;          /* +0x0C */
    unsigned int hdr;          /* +0x10 */
    unsigned int pad1[3];      /* +0x14..0x1F */
    unsigned int dst;          /* +0x20 */
};

/* 0x0000E7C0: compress/encode stream using bit_acc_feed_byte + bit_acc_push_f0f0 with progress cb. */
void bit_encode_stream(unsigned int *ctx_raw, unsigned short pct_start, unsigned short pct_end,
                  void (*progress_cb)(unsigned short))
{
    struct EncCtx *ctx = (struct EncCtx *)ctx_raw;
    struct BitAcc state;
    const unsigned char *p = (const unsigned char *)ctx->src;
    const unsigned char *end = p + ctx->len;

    zero_160_set_88((unsigned int *)&state, ctx->dst);
    while (state.full == 0u) {
        bit_acc_feed_byte(&state, *p++);
        g_enc_cnt_d4dc[0]++;
    }
    while (p < end) {
        bit_acc_push_f0f0(&state, *p++);
        if (progress_cb) {
            g_enc_cnt_d4dc[1]++;
            g_enc_cnt_d4dc[0]++;
            if (g_enc_cnt_d4dc[1] > 16384u) {
                unsigned int pct = pct_start + (g_enc_cnt_d4dc[0] * (pct_end - pct_start)) / ctx->len;
                progress_cb((unsigned short)pct);
                g_enc_cnt_d4dc[1] = 0u;
            }
        }
    }
    nop_f120();
    ctx->hdr = state.hdr;
    if (progress_cb)
        progress_cb(pct_end);
}
