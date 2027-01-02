#ifndef PMU_RESET_H
#define PMU_RESET_H

/* Reset of the calculator, which the boot loader does with the watchdog. */

void pmu_hw_reset(void);
void pmu_cmd_hw_reset(void);

#endif /* PMU_RESET_H */
