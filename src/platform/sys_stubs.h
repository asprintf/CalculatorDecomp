#ifndef SYS_STUBS_H
#define SYS_STUBS_H

/* System call and battery hooks that this BootROM build leaves empty. Most have no caller, so they are
   named by address. */

unsigned int *get_var_cc5c_addr(void);
int stub_zero_de80(int a);
int stub_zero_ded0(void);
void nop_ded8(); /* (file, line, code, argc, fmt, ...) */
int stub_zero_df6c(void);

#endif /* SYS_STUBS_H */
