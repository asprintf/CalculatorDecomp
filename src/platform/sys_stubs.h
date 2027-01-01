#ifndef SYS_STUBS_H
#define SYS_STUBS_H

/* Hooks that this boot ROM build leaves empty. The ones without a caller are named by address. */

unsigned int *get_errno_addr(void);
int batt_read_stub(int a);
int pmu_rails_busy_stub(void);
void log_stub(); /* (file, line, code, argc, fmt, ...) */
int boot_get_stage(void);

#endif /* SYS_STUBS_H */
