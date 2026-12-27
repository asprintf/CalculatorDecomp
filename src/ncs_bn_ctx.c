/* CFLAGS: -Os -fno-strict-aliasing */
/* NCS bigint context allocation and teardown (OpenSSL 0.9.7m bn_ctx.c). */

#include "libc.h"
#include "ncs_bn.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"

extern unsigned int g_ncs_fe40;
extern unsigned int g_ncs_fe44;

struct NcsBn {
    unsigned int *d;
    int top;
    int dmax;
    int neg;
    int flags;
};

struct NcsBnCtx {
    unsigned int tos;
    struct NcsBn bn[32];
    int flags;
};

/* 0x0001C840: allocate and zero 704-byte NCS context with refcount=1 at +0x284. */
unsigned int *Ncs_BnCtx_New(void)
{
    unsigned int *p = 0;

    if (DMC_Allocate_Memory(g_ncs_fe40, &p, 704u, 0u) == 0) {
        zero_704_bytes(p);
        *(unsigned int *)((unsigned char *)p + 644) = 1u;
    }
    return p;
}

/* 0x0001C7DC: free 32 NCS bigints at offset +4 (stride 20) and optionally struct. */
void ncs_bn_ctx_free(struct NcsBnCtx *ctx)
{
    int i;

    if (!ctx)
        return;
    for (i = 0; i < 32; i++)
        bn_clear_free(&ctx->bn[i]);
    if (ctx->flags & 1) {
        if (DMC_Deallocate_Memory(ctx) != 0)
            g_ncs_fe44 = 2u;
    }
}
