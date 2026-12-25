/* Clean-room batch 8b (-O2): PMU PLL configuration helper. */

#include "pmu.h"

extern unsigned int pmu_pll_idx_to_code(int idx);
extern int sram_veneer_1fc50(int a, int b);

/* 0x00006584: store PLL index at block+84 and apply PLL via SRAM hook. */
int sub_00006584(unsigned int ctx, int idx)
{
    unsigned int cfg = pmu_pack_pll_cfg(idx);
    unsigned int code = pmu_pll_idx_to_code(idx);

    *(unsigned char *)(ctx + 84) = (unsigned char)idx;
    return sram_veneer_1fc50((int)code, (int)cfg);
}
