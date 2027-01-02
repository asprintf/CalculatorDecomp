#ifndef LOGOS_H
#define LOGOS_H

/* Logo driver (30): pictures from a ZIP file that is part of the boot loader. */

struct DrvReq;
struct NuDriver;
struct Driver;

/* A picture, or several ones of the same size that make an animation. */
struct Logo {
    char name[30];
    unsigned short height;          /* +0x1E */
    unsigned short width;           /* +0x20 */
    unsigned short x;               /* +0x22 */
    unsigned short y;               /* +0x24 */
    unsigned int data_len;          /* +0x28 */
    unsigned int data_off;          /* +0x2C: in the file */
    unsigned int field_30;          /* +0x30 */
    unsigned int frames;            /* +0x34 */
    unsigned int frame_ticks;       /* +0x38 */
    unsigned int loop_ticks;        /* +0x3C: wait before the animation starts over */
};

struct LogosPriv {
    unsigned char unmounted;
    unsigned int mounted;
};

/* driver */
int logos_unmount(struct LogosPriv *logos);
void logos_close(struct LogosPriv *logos);
int logos_mount_defaults(struct Driver *drv);
int logos_open(struct Driver *drv);
int logo_parse_header(const char *name, const unsigned char *hdr, unsigned int len, struct Logo *out);
int logo_read_file(const char *name, void *dst, unsigned int skip, unsigned int len);
int logo_load(const char *name, struct Logo *out, void *pixels);
void logos_drv_ioctl(struct NuDriver *nu, struct DrvReq *req);

/* client */
struct Driver *logos_get_handle(void);
int logos_ioctl(struct DrvReq *req);
int logos_cmd_read_pixels(const char *name, void *pixels);
int logos_cmd_get_info(const char *name, struct Logo *out);

#endif /* LOGOS_H */
