/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
/* Constructors, memory pools and Application_Initialize. */

#include "app_init.h"
#include "boot.h"
#include "drv.h"
#include "fatal_err.h"
#include "model.h"
#include "nu_internal.h"
#include "nucleus/nucleus.h"
#include "tlv.h"

struct MemPoolBase {
    unsigned char pad[0x20AC];
    void *ptr;
};

extern unsigned int g_init_array_start;
extern unsigned int g_var_8ba8;
extern unsigned int g_nu_tick_start;

/* call every constructor in g_init_array_start. */
void run_init_array(void)
{
    void (**fn)(void) = (void (**)(void))&g_init_array_start;
    void (**end)(void) = (void (**)(void))&g_var_8ba8;

    while (fn < end) {
        (*fn)();
        fn++;
    }
}

void nu_nop(void) {}

void init_mem_pools(void)
{
    struct MemPoolBase *b = (struct MemPoolBase *)&g_nu_tick_start;
    int r = sys_create_mem_pools(b->ptr);
    if (r != 0)
        fatal_error_handler(r);
}

/* return Nucleus clock ticks elapsed since g_nu_tick_start. */
unsigned int nu_elapsed_ticks(void)
{
    return TMT_Retrieve_Clock() - g_nu_tick_start;
}

/* record start tick and arg, configure fatal hooks, create Main task. */
void Application_Initialize(unsigned int arg)
{
    struct AppBase {
        unsigned int tick;
        unsigned char tcb[0xA8];
        unsigned char stack[0x2000];
        unsigned int arg;
    };
    struct AppBase *b = (struct AppBase *)&g_nu_tick_start;
    int r;

    b->tick = TMT_Retrieve_Clock();
    b->arg = arg;
    fatal_set_hook0((unsigned int)nu_nop);
    fatal_set_mode(1u);
    r = TCC_Create_Task(b->tcb, "Main", boot_stage1_init, 0u, 0,
                    b->stack, 0x2000u, 20u, 5u, 10u, 12u);
    if (r != 0)
        fatal_error_handler(r);
}

/* run init array, IRQ init, driver init, and boot NAND check. */
void boot_stage1_init(void)
{
    run_init_array();
    int r = irq4_dispatch_ff2c();
    if (r != 0)
        fatal_error_handler(r);
    drv_init_all();
    init_ec00_once();
    boot_check_nand();
}
