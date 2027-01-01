#ifndef MODEL_H
#define MODEL_H

/* Model detection, chip ID cache and stack guard. */

struct Driver;
struct NuDriver;

/* Miscellaneous registers. */
struct MiscRegs {
    unsigned int chip_id;           /* +0x00: ID in bits 0-23, tag in bits 24-31 */
    unsigned int pad_04;
    unsigned int reset;             /* +0x08: write 2 to reset the chip */
};

#define MISC ((volatile struct MiscRegs *)0x900A0000u)

/* Chip ID read once at startup: id is 0x202 on the CX II, 0x101 and 0x10 on older models. */
struct MiscIdCache {
    unsigned int id;
    unsigned char tag;
    unsigned int field_08;
};

extern struct MiscIdCache g_misc_id;

void __stack_chk_fail(void);
void stack_guard_init(void);
struct NuDriver *drv_get_nu_driver(struct Driver *drv);
void misc_cache_chip_id(void);
int is_model_cx2(void);
int is_model_101(void);
int thunk_is_model_cx2(void);
int return_one(void);

#endif /* MODEL_H */
