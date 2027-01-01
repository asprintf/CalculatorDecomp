#ifndef FATAL_ERR_H
#define FATAL_ERR_H

/* Fatal error hook registration and reset handler (src/boot/fatal_err.c). */

void fatal_set_hook0(unsigned int val);
void fatal_set_hook1(unsigned int val);
void fatal_set_mode(unsigned int val);
unsigned int fatal_get_mode(void);
void fatal_error_handler(int code);

#endif /* FATAL_ERR_H */
