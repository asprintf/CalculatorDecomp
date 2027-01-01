#ifndef ISRMGR_H
#define ISRMGR_H

/* GPIO interrupt manager (ISRMGR): one handler per GPIO. */

int isrmgr_deinit(void);
int isrmgr_register_slot(unsigned int slot, unsigned int handler, unsigned int *old_out);
int isrmgr_init(void);
void isrmgr_hisr_trigger(void);
void isrmgr_hisr_handler(void);

#endif /* ISRMGR_H */
