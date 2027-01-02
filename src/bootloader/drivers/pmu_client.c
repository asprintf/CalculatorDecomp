/* CFLAGS: -Os -fstack-protector */
/* Client wrappers for the PMU driver (15). */

#include "pmu_client.h"
#include "pmu.h"
#include "pmu_reset.h"
#include "drv.h"

void pmu_cmd_hw_reset(void)
{
    struct DrvReq req;
    req.cmd = 0x409u;
    drv_ioctl(pmu_get_handle(), &req);
}

void pmu_cmd_reset(void)
{
    if (g_pmu_client.direct_reads)
        pmu_hw_reset();
    else
        pmu_cmd_hw_reset();
}
