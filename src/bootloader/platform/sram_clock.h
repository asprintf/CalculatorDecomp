#ifndef SRAM_CLOCK_H
#define SRAM_CLOCK_H

/* Clock changes that run from SRAM (sram_clock.c and sleep.S). */

struct ClockStep {
    unsigned int hz;
    unsigned int pll;               /* value for PMU->pll_ctrl */
};

extern const struct ClockStep g_sram_clock_steps[6];

unsigned int sram_pll_to_hz(unsigned int pll);
unsigned short sram_read_ticks(void);
void sram_delay_us(unsigned int us);
unsigned int sram_find_clock_step(unsigned int hz);
int sram_clock_is_slowest(void);
void sram_enter_self_refresh(void);
void sram_apply_pll(unsigned int pll);
void sram_leave_self_refresh(void);
void sram_speed_up(unsigned int pll, unsigned int read_delay, unsigned int refresh);
unsigned int sram_slow_down(void);
void sram_idle_slow(void);

/* sleep.S */
void pwr_delay(void);
void pwr_drain_wb(void);
void pwr_idle(void);

#endif /* SRAM_CLOCK_H */
