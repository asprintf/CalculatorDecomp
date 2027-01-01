/* CFLAGS: -O2 */
/* Free NCS memory and the buffers NCS calls return. */

#include "ncs.h"
#include "nu_internal.h"
#include "nucleus/nucleus.h"

void ncs_crypto_free(void *p)
{
    if (DMC_Deallocate_Memory(p))
        g_ncs_last_error = 3;
}

/* free the buffer that an NCS call returned through *p. */
int ncs_free_result(unsigned int *p)
{
    unsigned int rc;

    if (!p || *p == 0) {
        rc = -5251;
    } else {
        rc = DMC_Deallocate_Memory((void *)*p);
        if (rc != 0)
            g_ncs_last_error = 2;
    }
    return rc;
}
