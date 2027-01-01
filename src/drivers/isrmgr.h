#ifndef ISRMGR_H
#define ISRMGR_H

/* GPIO interrupt manager (ISRMGR): one handler per GPIO. */

int isrmgr_deinit(void);
int isrmgr_register_slot(unsigned int slot, void (*handler)(), void (**old_out)());
int isrmgr_init(void);
void isrmgr_hisr_trigger(void);
void isrmgr_hisr_handler(void);

struct IsrSlot;

int isrmgr_clear_slot(unsigned int slot);
int isrmgr_get_slot(unsigned int slot, struct IsrSlot *out);

#endif /* ISRMGR_H */
