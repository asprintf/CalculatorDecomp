#ifndef DEBUG_LOG_H
#define DEBUG_LOG_H

/* Messages of the drivers, with the place in TI's source they come from. */

void debug_log(const char *file, int line, unsigned int code, int level, const char *fmt, ...);

#endif /* DEBUG_LOG_H */
