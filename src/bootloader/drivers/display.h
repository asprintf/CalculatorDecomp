#ifndef DISPLAY_H
#define DISPLAY_H

/* Display driver (31). On request it keeps a picture in memory that it copies to the LCD with every frame, so
   drawing does not show half-finished pictures. */

#include "nucleus/nucleus.h"

struct Driver;
struct DrvReq;

/* DMA transfers that are running */
#define DISPLAY_DMA_SHOW     1
#define DISPLAY_DMA_CAPTURE  2

struct DisplayPriv {
    unsigned int initialized;       /* +0x00 */
    void *buffer;                   /* +0x04: the picture */
    void *capture_buffer;           /* +0x08: where display_cmd_capture copies it */
    unsigned int size;              /* +0x0C */
    struct NuAppTimer timer;        /* +0x10 */
    volatile unsigned short dma;    /* +0x54 */
    unsigned int buffered;          /* +0x58: 1 = copy the picture with every frame */
    unsigned int capture_sem[10];   /* +0x5C */
    unsigned int hisr[22];          /* +0x84 */
    unsigned char hisr_stack[2048]; /* +0xDC */
};

/* driver */
void display_set_dma_busy(struct DisplayPriv *disp);
void display_clear_dma_busy(struct DisplayPriv *disp);
void display_shown(unsigned int flags, unsigned int arg);
int display_init(struct Driver *drv);
void display_power_down(struct DisplayPriv *disp);
void display_suspend(struct Driver *drv);
void display_show(struct DisplayPriv *disp);
void display_resume(struct Driver *drv);
void display_start_capture(struct DisplayPriv *disp);
void display_irq_init(struct DisplayPriv *disp);
void display_start_buffering(struct DisplayPriv *disp);
void display_hisr(void);
void display_wait_vcomp(void);
void display_timer(unsigned int arg);
void display_lisr(void);
void display_irq_deinit(struct DisplayPriv *disp);
void display_stop_buffering(struct DisplayPriv *disp);
void display_close(struct Driver *drv);
void display_drv_ioctl(struct NuDriver *nu, struct DrvReq *req);
void display_captured(unsigned int flags, unsigned int arg);

/* client */
struct Driver *display_get_handle(void);
int display_ioctl(struct DrvReq *req);
int display_cmd_capture(void);
int display_cmd_set_capture_buffer(void *buf);
void *display_cmd_get_buffer(void);
int display_cmd_set_buffered(int on);
int display_cmd_on(void);
int display_cmd_off(void);

#endif /* DISPLAY_H */
