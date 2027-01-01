#ifndef WATCHDOG_H
#define WATCHDOG_H

/* SP805 watchdog. */

int wdog_disable(void);
int wdog_sp805_init(unsigned char flag);

#endif /* WATCHDOG_H */
