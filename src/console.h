#ifndef CONSOLE_H
#define CONSOLE_H

/* Serial port used by the console (0 or 1), and the driver handles of both ports
   (opened on first use by drv7_get_handle). */
struct Console {
    unsigned char port;
    void *handles[2];
};
extern struct Console g_console;

#endif /* CONSOLE_H */
