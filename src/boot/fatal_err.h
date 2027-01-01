#ifndef FATAL_ERR_H
#define FATAL_ERR_H

/* Fatal error hook registration and reset handler. */

void fatal_set_hook0(void (*hook)(int code));
void fatal_set_hook1(void (*hook)(void));
void fatal_set_mode(int mode);
int fatal_get_mode(void);
void fatal_error_handler(int code);

#endif /* FATAL_ERR_H */
