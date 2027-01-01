#ifndef PMU_CLIENT_H
#define PMU_CLIENT_H

/* Client wrappers for the PMU driver (15). */

void *pmu_get_handle(void);
unsigned int pmu_cmd_get_on_key_level(void);
void pmu_cmd_clear_804_bit8(void);
unsigned int pmu_cmd_reset(void);
int pmu_cmd_810_bit0_is_clear(void);
void pmu_cmd_restore_clocks(void);
unsigned char pmu_cmd_enter_sleep(unsigned int val);
unsigned int pmu_cmd_apply_pending_freq(void);
void pmu_cmd_set_mode(unsigned int val);
unsigned int clock_get_apb(void);
unsigned int clock_get_ahb(void);
unsigned int clock_get_cpu(void);
unsigned char TI_PMU_wakeupStatus(void);
void pmu_cmd_wakeup_enable(unsigned int val);
void pmu_cmd_periph_on(unsigned int val);
void pmu_cmd_periph_off(unsigned int val);

#endif /* PMU_CLIENT_H */
