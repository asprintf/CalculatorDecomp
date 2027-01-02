#ifndef TCS_H
#define TCS_H

/* Nucleus PLUS v1.15 supplemental task services. */

#define NU_NO_PREEMPT   8
#define NU_PREEMPT      10

unsigned int TCS_Change_Preemption(unsigned int preempt);      /* returns the old setting */

#endif /* TCS_H */
