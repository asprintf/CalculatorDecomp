/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Model detection, chip ID cache and stack guard. */

#include "model.h"
#include "drv.h"
#include "fatal_err.h"
#include "update.h"

extern unsigned int __stack_chk_guard;

void __stack_chk_fail(void) { fatal_error_handler(16); }

void stack_guard_init(void)
{
    if (!__stack_chk_guard)
        __stack_chk_guard = (unsigned int)boot_seed_rand_chip_id();
}

/* override the cached chip ID. */
void misc_set_chip_id(unsigned int id, unsigned char tag)
{
    g_misc_id.id = id;
    g_misc_id.tag = tag;
}

void misc_set_field_8(unsigned int val)
{
    g_misc_id.field_08 = val;
}

int stub_zero_116a4(void) { return 0; }

int stub_zero_116ac(void) { return 0; }

/* return the Nucleus driver that requests to drv go to: its own, or an external one. */
struct NuDriver *drv_get_nu_driver(struct Driver *drv)
{
    if (!drv)
        return 0;
    if (drv->use_ext_nu)
        return drv->ext_nu;
    return &drv->nu;
}

void misc_cache_chip_id(void)
{
    if (g_misc_id.id)
        return;
    g_misc_id.id = MISC->chip_id & 0x00FFFFFFU;
    g_misc_id.tag = (unsigned char)(MISC->chip_id >> 24);
}

int is_aladdin(void)
{
    misc_cache_chip_id();
    return g_misc_id.id == CHIP_ID_ALADDIN;
}

int is_firebird(void)
{
    misc_cache_chip_id();
    return g_misc_id.id == CHIP_ID_FIREBIRD;
}

int is_phoenix(void)
{
    misc_cache_chip_id();
    return g_misc_id.id == CHIP_ID_PHOENIX;
}

/* a Phoenix whose chip ID has a tag byte of zero. */
int is_phoenix_tag0(void)
{
    misc_cache_chip_id();
    if (g_misc_id.id != CHIP_ID_PHOENIX)
        return 0;
    return g_misc_id.tag == 0;
}

int thunk_is_aladdin(void)
{
    return is_aladdin();
}

int thunk_is_firebird(void)
{
    return is_firebird();
}

int thunk_is_phoenix(void)
{
    return is_phoenix();
}

int return_one(void)
{
    return 1;
}

int return_zero(void)
{
    return 0;
}
