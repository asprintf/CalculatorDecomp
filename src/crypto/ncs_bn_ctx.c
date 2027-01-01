/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Big number scratch contexts. */

#include "libc.h"
#include "ncs_bn.h"
#include "nucleus/nucleus.h"
#include "rom_misc.h"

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

extern unsigned int *g_ncs_fe40;
extern unsigned int g_ncs_fe44;

/* free 32 NCS bigints at offset +4 (stride 20) and optionally struct. */
void BN_CTX_free(struct NcsBnCtx *ctx)
{
    int i;

    if (!ctx)
        return;
    for (i = 0; i < 32; i++)
        BN_clear_free(&ctx->bn[i]);
    if (ctx->flags & 1) {
        if (DMC_Deallocate_Memory(ctx) != 0)
            g_ncs_fe44 = 2u;
    }
}

void BN_CTX_init(void *p) { memset(p, 0, 0x2C0); }

/* allocate and zero 704-byte NCS context with refcount=1 at +0x284. */
unsigned int *BN_CTX_new(void)
{
    unsigned int *p = 0;

    if (DMC_Allocate_Memory(g_ncs_fe40, &p, 704u, 0u) == 0) {
        BN_CTX_init(p);
        *(unsigned int *)((unsigned char *)p + 644) = 1u;
    }
    return p;
}
