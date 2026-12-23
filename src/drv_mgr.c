/* CFLAGS: -Os */
/* Device manager: lookup/open, ioctl dispatch, close, and small helpers. */

struct DrvReq {
    unsigned int cmd;
    unsigned int flags;
    int status;
    unsigned int arg0;
    unsigned int arg1;
    unsigned int pad[5];
};

struct DrvObj {
    unsigned int pad0[2];
    int (*open_fn)(struct DrvObj *drv);
    unsigned int nu_drv;
    int is_open;
    unsigned int pad1[20];
    unsigned int id;
    unsigned int sub_id;
};

extern struct DrvObj **get_var_8ba8_addr(void);
extern int get_init_table_count(void);
extern void *obj_get_name(struct DrvObj *drv);
extern int nu_invoke_cb_16aa0(void *obj, void *req);
extern int nu_delete_driver_16bbc(void *obj);

/* 0x00011578 */
struct DrvObj *drv_open(unsigned int id, unsigned int sub_id)
{
    struct DrvObj **tbl = get_var_8ba8_addr();
    int count = get_init_table_count();
    int i;

    for (i = 0; i < count; i++) {
        struct DrvObj *drv = tbl[i];
        if (drv->id == id &&
            (sub_id == 0xFFFFFFFFu || sub_id == (drv->sub_id & 0x7FFFFFFFu)) &&
            drv->is_open == 0 &&
            drv->open_fn(drv) != 0)
            return tbl[i];
    }
    return 0;
}

/* 0x00011604 */
struct DrvObj *drv_open_active(unsigned int id, unsigned int sub_id)
{
    struct DrvObj **tbl = get_var_8ba8_addr();
    int count = get_init_table_count();
    int i;

    for (i = 0; i < count; i++) {
        struct DrvObj *drv = tbl[i];
        if (drv->id == id &&
            sub_id == drv->sub_id &&
            drv->is_open != 0 &&
            drv->open_fn(drv) != 0)
            return tbl[i];
    }
    return 0;
}

/* 0x000119B4 */
int drv_ioctl(struct DrvObj *drv, struct DrvReq *req)
{
    if (!drv)
        return -4;
    if (!req)
        return -15;
    if (!drv->nu_drv)
        return -51;
    return nu_invoke_cb_16aa0(obj_get_name(drv), req);
}

/* 0x000119F4 */
int drv_get_u32_79(struct DrvObj *drv, unsigned int *out)
{
    struct DrvReq req;
    int ret;

    req.cmd = 0x79u;
    ret = drv_ioctl(drv, &req);
    if (!out)
        return -15;
    if (ret == 0)
        *out = req.arg0;
    return ret;
}

/* 0x00011A34 */
int drv_get_u32_78(struct DrvObj *drv, unsigned int *out)
{
    struct DrvReq req;
    int ret;

    req.cmd = 0x78u;
    ret = drv_ioctl(drv, &req);
    if (!out)
        return -15;
    if (ret == 0)
        *out = req.arg0;
    return ret;
}

/* 0x00011A74 */
int drv_cmd_6e_6f(struct DrvObj *drv, int flag)
{
    struct DrvReq req;

    req.cmd = (flag == 0) ? 0x6Eu : 0x6Fu;
    return drv_ioctl(drv, &req);
}

/* 0x00011AA0 */
int drv_cmd_2_3(struct DrvObj *drv, int flag)
{
    struct DrvReq req;

    req.cmd = (flag == 0) ? 2u : 3u;
    return drv_ioctl(drv, &req);
}

/* 0x00011ACC */
int drv_close(struct DrvObj *drv)
{
    struct DrvReq req;

    if (!drv)
        return -4;
    if (!drv->nu_drv)
        return 0;
    req.cmd = 7u;
    nu_invoke_cb_16aa0(obj_get_name(drv), &req);
    nu_delete_driver_16bbc(obj_get_name(drv));
    drv->nu_drv = 0;
    return 0;
}
