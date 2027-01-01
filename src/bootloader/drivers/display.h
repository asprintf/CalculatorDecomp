#ifndef DISPLAY_H
#define DISPLAY_H

/* Client wrappers for the display driver (31). */

struct Driver;
struct DrvReq;

struct Driver *display_get_handle(void);
int display_ioctl(struct DrvReq *req);
int display_cmd_1001(void);
int display_cmd_1002(void);

#endif /* DISPLAY_H */
