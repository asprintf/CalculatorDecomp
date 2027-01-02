#ifndef TIME_H
#define TIME_H

struct tm;

/* seconds since 1970, from the real-time clock. t may be 0. */
unsigned int time(unsigned int *t);
struct tm *localtime(const unsigned int *t);

#endif /* TIME_H */
