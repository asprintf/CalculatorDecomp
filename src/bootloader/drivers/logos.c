/* CFLAGS: -Os -fstack-protector */
/* Logo driver (30) and its client wrappers. */

#include "logos.h"
#include "console.h"
#include "drv.h"
#include "filesystem.h"
#include "libc.h"
#include "posix.h"
#include "tlv.h"
#include "uart.h"

#define LOGO_HEADER_SIZE  52

extern const unsigned char g_logo_zip[], g_logo_zip_end[];
extern const char g_logo_drive[];          /* "M" */

int logos_unmount(struct LogosPriv *logos)
{
    int rc;

    if (logos->unmounted) {
        rc = -103;
    } else {
        zip_drive_unmount(g_logo_drive);
        rc = 0;
    }
    logos->unmounted = 1;
    return rc;
}

void logos_close(struct LogosPriv *logos)
{
    logos_unmount(logos);
    logos->mounted = 0;
}

int logos_mount_defaults(struct Driver *drv)
{
    struct LogosPriv *logos = drv->priv;

    drv->name = "logos{defaults}";
    logos->unmounted = 0;
    if (zip_drive_mount(g_logo_drive, "LOGO", g_logo_zip, g_logo_zip_end - g_logo_zip) != 0)
        return 0;
    console_puts_if_enabled(drv, "Failed to mount Default Logo Drive\r\n");
    drv->name = "logos{panic}";
    logos->unmounted = 1;
    return -102;
}

int logos_open(struct Driver *drv)
{
    struct LogosPriv *logos = drv->priv;
    int rc;

    drv->name = "logos{defaults}";
    rc = logos_mount_defaults(drv);
    if (rc == 0)
        logos->mounted = 1;
    console_printf("\x1b[0;35m");
    console_printf("Logo Driver source change notice: %s\n", drv->name);
    console_printf("\x1b[0m");
    console_printf("\x1b[0m");
    return rc;
}

/* read the tags at the start of a picture file. Returns -110 if the size does not fit the other values. */
int logo_parse_header(const char *name, const unsigned char *hdr, unsigned int len, struct Logo *out)
{
    const unsigned char *p;

    strncpy(out->name, name, sizeof(out->name));
    out->frames = 1;
    out->x = 0;
    out->y = 0;
    out->frame_ticks = 1;
    out->loop_ticks = 1;
    out->field_30 = 0;
    for (p = tlv_next_entry(hdr, len); p; p = tlv_next_entry(p, hdr + len - p)) {
        unsigned int tag = read_be16_mask(p);
        unsigned int n = tlv_read_len(p);
        const unsigned char *val = asn1_skip_hdr((unsigned char *)p);

        switch (tag) {
        case 0x6100:
            memcpy(&out->width, val, n < 2 ? n : 2);
            out->width = (out->width >> 8) | (out->width << 8);
            break;
        case 0x6200:
            memcpy(&out->height, val, n < 2 ? n : 2);
            out->height = (out->height >> 8) | (out->height << 8);
            break;
        case 0x6300:
            memcpy(&out->x, val, n < 2 ? n : 2);
            out->x = (out->x >> 8) | (out->x << 8);
            break;
        case 0x6400:
            memcpy(&out->y, val, n < 2 ? n : 2);
            out->y = (out->y >> 8) | (out->y << 8);
            break;
        case 0x6500:
            out->data_len = n;
            out->data_off = val - hdr;
            break;
        case 0x6600:
            memcpy(&out->field_30, val, n < 4 ? n : 4);
            out->field_30 = ((out->field_30 & 0xFF00) >> 8) | ((out->field_30 << 8) & 0xFFFF);
            break;
        case 0x6700:
            memcpy(&out->frames, val, n < 4 ? n : 4);
            out->frames = ((out->frames & 0xFF00) >> 8) | ((out->frames << 8) & 0xFFFF);
            break;
        case 0x6800:
            memcpy(&out->frame_ticks, val, n < 4 ? n : 4);
            out->frame_ticks = ((out->frame_ticks & 0xFF00) >> 8) | ((out->frame_ticks << 8) & 0xFFFF);
            break;
        case 0x6900:
            memcpy(&out->loop_ticks, val, n < 4 ? n : 4);
            out->loop_ticks = ((out->loop_ticks & 0xFF00) >> 8) | ((out->loop_ticks << 8) & 0xFFFF);
            break;
        }
    }
    if (out->frames * 2 * out->width * out->height != out->data_len) {
        memset(out, 0, sizeof(*out));
        return -110;
    }
    return 0;
}

/* read len bytes that come after the first skip ones. There is no seek, so dst also takes the skipped bytes. */
int logo_read_file(const char *name, void *dst, unsigned int skip, unsigned int len)
{
    char path[256];
    struct File *f;
    unsigned int n;
    int rc;

    snprintf_wrapper(path, sizeof(path), "%s:/%s", g_logo_drive, name);
    f = fopen(path, "rb");
    if (!f)
        return -104;
    if (skip) {
        n = len < skip ? len : skip;
        do {
            unsigned int got = fread(dst, 1, n, f);

            skip -= got;
            if (got != n && skip)
                goto read_error;
        } while (skip);
    }
    memset(dst, 0, len);
    if (fread(dst, 1, len, f) != len) {
read_error:
        fclose(f);
        return -105;
    }
    rc = fclose(f);
    if (rc != 0)
        rc = -106;
    return rc;
}

/* read the description of a picture, its pixels, or both. */
int logo_load(const char *name, struct Logo *out, void *pixels)
{
    unsigned char hdr[LOGO_HEADER_SIZE];
    struct Logo logo;
    int rc;

    rc = logo_read_file(name, hdr, 0, LOGO_HEADER_SIZE);
    if (rc != 0)
        return rc;
    if (logo_parse_header(name, hdr, LOGO_HEADER_SIZE, &logo) != 0)
        return -110;
    if (pixels) {
        int rc2 = logo_read_file(name, pixels, logo.data_off, logo.data_len);

        if (rc2 != 0)
            return rc2;
    }
    if (out)
        *out = logo;
    return rc;
}

void logos_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv;
    struct LogosPriv *logos;
    const char *name;
    void *dst;

    req->status = -15;
    drv = (struct Driver *)nu->info;
    logos = drv->priv;
    if (!logos)
        return;
    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
        drv->verbose = 0;
        drv->name = "logos{uninitialized}";
        break;
    case 7:
        logos_close(logos);
        break;
    case 100:
    case 101:
        break;
    case 1001:
        name = (const char *)req->arg0;
        dst = (void *)req->arg1;
        if (!logos->mounted)
            req->status = logos_open(drv);
        if (req->status == 0)
            req->status = logo_load(name, dst, 0);
        break;
    case 1002:
        name = (const char *)req->arg0;
        if (!logos->mounted)
            req->status = logos_open(drv);
        if (req->status == 0)
            req->status = logo_load(name, 0, (void *)req->arg1);
        break;
    default:
        req->status = -6;
        break;
    }
}

struct Driver *g_logos_handle = 0;

struct Driver *logos_get_handle(void)
{
    if (!g_logos_handle)
        g_logos_handle = drv_open(30, -1);
    return g_logos_handle;
}

int logos_ioctl(struct DrvReq *req)
{
    struct Driver *drv = logos_get_handle();

    if (!drv)
        return -6;
    drv_ioctl(drv, req);
    return req->status;
}

int logos_cmd_read_pixels(const char *name, void *pixels)
{
    struct DrvReq req;

    if (!pixels)
        return -15;
    if (!name)
        return -101;
    req.cmd = 1002;
    req.timeout = 0;
    req.arg0 = (unsigned int)name;
    req.arg1 = (unsigned int)pixels;
    return logos_ioctl(&req);
}

int logos_cmd_get_info(const char *name, struct Logo *out)
{
    struct DrvReq req;

    if (!out)
        return -15;
    if (!name)
        return -101;
    req.cmd = 1001;
    req.timeout = 0;
    req.arg0 = (unsigned int)name;
    req.arg1 = (unsigned int)out;
    return logos_ioctl(&req);
}
