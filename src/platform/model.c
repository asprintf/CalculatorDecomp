/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Model detection, chip ID cache and stack guard. */

#include "model.h"
#include "drv.h"
#include "fatal_err.h"
#include "update.h"

extern unsigned int __stack_chk_guard;
extern volatile unsigned int g_mmio_misc;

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
    g_misc_id.id = g_mmio_misc & 0x00FFFFFFU;
    g_misc_id.tag = (unsigned char)(g_mmio_misc >> 24);
}

int is_model_cx2(void)
{
    misc_cache_chip_id();
    return g_misc_id.id == 0x202u;
}

int is_model_101(void)
{
    misc_cache_chip_id();
    return g_misc_id.id == 0x101u;
}

int is_model_10(void)
{
    misc_cache_chip_id();
    return g_misc_id.id == 0x10u;
}

/* chip ID is 0x10 and its tag byte is zero. */
int is_model_10_tag0(void)
{
    misc_cache_chip_id();
    if (g_misc_id.id != 0x10u)
        return 0;
    return g_misc_id.tag == 0;
}

int thunk_is_model_cx2(void)
{
    return is_model_cx2();
}

int thunk_is_model_101(void)
{
    return is_model_101();
}

int thunk_is_model_10(void)
{
    return is_model_10();
}

int return_one(void)
{
    return 1;
}

int return_zero(void)
{
    return 0;
}
