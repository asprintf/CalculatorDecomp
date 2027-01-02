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

/* Chip ID of each generation, under TI's codenames. */
#define CHIP_ID_PHOENIX   0x10u     /* TI-Nspire (Clickpad and Touchpad) */
#define CHIP_ID_FIREBIRD  0x101u    /* TI-Nspire CX, and the CM ("Rabbit") */
#define CHIP_ID_ALADDIN   0x202u    /* TI-Nspire CX II */

/* Prints a message with the place in the source it comes from (debug_log in the boot loader). */
typedef void (*LogFn)(const char *file, int line, unsigned int code, int level, const char *fmt, ...);

/* Chip ID read once at startup. */
struct MiscIdCache {
    unsigned int id;
    unsigned char tag;
    LogFn log;                  /* given to every driver */
};

extern struct MiscIdCache g_misc_id;

void __stack_chk_fail(void);
void stack_guard_init(void);
struct NuDriver *drv_get_nu_driver(struct Driver *drv);
void misc_cache_chip_id(void);
int is_aladdin(void);
int is_firebird(void);
int thunk_is_aladdin(void);
int return_one(void);
void misc_set_chip_id(unsigned int id, unsigned char tag);
void misc_set_log(LogFn log);
int stub_zero_116a4(void);
int stub_zero_116ac(void);
int is_phoenix(void);
int is_phoenix_tag0(void);
int thunk_is_firebird(void);
int thunk_is_phoenix(void);
int return_zero(void);

#endif /* MODEL_H */
