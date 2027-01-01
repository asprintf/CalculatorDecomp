#ifndef MODEL_H
#define MODEL_H

/* Model detection, chip ID cache and stack guard. */

struct DrvObj;

/* Chip ID read once at startup: id is 0x202 on the CX II, 0x101 and 0x10 on older models. */
struct MiscIdCache {
    unsigned int id;
    unsigned char tag;
    unsigned int field_08;
};

extern struct MiscIdCache g_misc_id;

void __stack_chk_fail(void);
void stack_guard_init(void);
void *obj_get_name(struct DrvObj *drv);
void misc_cache_chip_id(void);
int is_model_cx2(void);
int is_model_101(void);

#endif /* MODEL_H */
