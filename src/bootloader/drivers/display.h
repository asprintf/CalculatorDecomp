#ifndef DISPLAY_H
#define DISPLAY_H

/* Client wrappers for the display driver (31). */

struct Driver;
struct DrvReq;

struct Driver *display_get_handle(void);
int display_ioctl(struct DrvReq *req);
int display_cmd_on(void);
int display_cmd_off(void);

#endif /* DISPLAY_H */
