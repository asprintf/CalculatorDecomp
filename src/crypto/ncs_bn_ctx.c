/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Big number scratch contexts. */

#include "ncs.h"
#include "libc.h"
#include "ncs_bn.h"
#include "nucleus/nucleus.h"

/* wipe and free the numbers of a context, and the context if it was allocated. */
void BN_CTX_free(struct NcsBnCtx *ctx)
{
    int i;

    if (!ctx)
        return;
    for (i = 0; i < NCS_BN_CTX_NUM; i++)
        BN_clear_free(&ctx->bn[i]);
    if (ctx->flags & 1) {
        if (DMC_Deallocate_Memory(ctx) != 0)
            g_ncs_last_error = 2u;
    }
}

void BN_CTX_init(struct NcsBnCtx *ctx) { memset(ctx, 0, sizeof(*ctx)); }

/* allocate an empty context. */
struct NcsBnCtx *BN_CTX_new(void)
{
    struct NcsBnCtx *ctx = 0;

    if (DMC_Allocate_Memory(g_ncs_mem_pool, (void **)&ctx, sizeof(*ctx), 0u) == 0) {
        BN_CTX_init(ctx);
        ctx->flags = 1;
    }
    return ctx;
}
