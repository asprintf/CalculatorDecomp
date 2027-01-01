#ifndef TIMER_H
#define TIMER_H

/* timer driver (6): delays, SP804 save and restore, polling with a timeout. */

unsigned int timer2_read_inv16(void);
unsigned int timer2_read_inv16_thunk(void);
void delay_ms(unsigned int ms);
void delay_ms_thunk(unsigned int ms);
int poll_until_timeout(int (*pred)(void *), void *arg, unsigned int timeout);

#endif /* TIMER_H */
