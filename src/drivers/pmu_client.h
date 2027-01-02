#ifndef PMU_CLIENT_H
#define PMU_CLIENT_H

/* Client wrappers for the PMU driver (15). */

struct Driver;

struct Driver *pmu_get_handle(void);
unsigned int pmu_cmd_get_on_key_level(void);
void pmu_cmd_clear_804_bit8(void);
void pmu_cmd_reset(void);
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
void pmu_cmd_set_830_834_field(unsigned int a, unsigned int b);
void pmu_cmd_prepare_sleep(void);
unsigned int pmu_cmd_1016(void);
void pmu_cmd_1015(unsigned int val);
unsigned char pmu_cmd_get_rail(unsigned int val);
void pmu_cmd_set_rail(unsigned int a, unsigned int b);
void pmu_cmd_set_804_bit8(void);
void pmu_cmd_set_800_mode(unsigned int a, unsigned int b);
unsigned int pmu_cmd_get_810_bit4(void);
unsigned int pmu_cmd_get_810_bit0(void);
unsigned char pmu_cmd_get_last_step(void);
unsigned int pmu_cmd_get_osc_step(void);
unsigned char pmu_cmd_get_freq_step(void);
void pmu_cmd_set_818_bit4(unsigned int val);
unsigned int pmu_cmd_get_clock_reg(void);
unsigned int pmu_cmd_get_pll_clock(void);
unsigned int pmu_cmd_get_apb_clock(void);
unsigned int pmu_cmd_get_ahb_clock(void);
unsigned int pmu_cmd_get_cpu_clock(void);
void pmu_cmd_1009(unsigned int val);
void pmu_cmd_wakeup_ack_all(void);
void pmu_cmd_wakeup_ack(unsigned int val);
void pmu_cmd_wakeup_disable(unsigned int val);
void pmu_cmd_rails_off(void);
unsigned int pmu_cmd_periph_is_off(unsigned int val);
void pmu_cmd_1012(void);
void pmu_cmd_1011(void);

#endif /* PMU_CLIENT_H */
