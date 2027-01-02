/* CFLAGS: -Os -fstack-protector */
/* Size of the SDRAM. */

#include "sdram.h"
#include "sdram_ctrl.h"
#include "model.h"

/* the size set in the memory controller of the calculators before the CX II, in MB. */
int sdram_size_mb_ctrl(void)
{
    unsigned int config = *(volatile unsigned int *)0x8FFF000Cu;

    return 1 << ((config & 7) + 2 + ((config >> 3) & 7));
}

unsigned int sdram_size_mb_cx2(void)
{
    if (is_aladdin())
        return sdram_total_size();
    return sdram_size_mb_ctrl();
}
