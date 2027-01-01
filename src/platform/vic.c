/* CFLAGS: -Os -fstack-protector */
/* PL190 interrupt controller. */

#include "vic.h"
#include "model.h"

/* Registers of the ARM PL190. */
struct VicRegs {
    unsigned int irq_status;        /* +0x00 */
    unsigned int fiq_status;        /* +0x04 */
    unsigned int raw_intr;          /* +0x08 */
    unsigned int int_select;        /* +0x0C: 1 = FIQ, 0 = IRQ */
    unsigned int int_enable;        /* +0x10: write 1 to enable */
    unsigned int int_enable_clear;  /* +0x14 */
    unsigned int soft_int;          /* +0x18 */
    unsigned int soft_int_clear;    /* +0x1C */
    unsigned int pad_20[4];
    unsigned int vect_addr;         /* +0x30 */
    unsigned int def_vect_addr;     /* +0x34 */
    unsigned int pad_38[1002];
    unsigned int periph_id[4];      /* +0xFE0 */
};

#define VIC ((volatile struct VicRegs *)0xDC000000u)
#define VIC_VECT_ADDRS ((volatile unsigned int *)0xDC000100u)
#define VIC_VECT_CNTLS ((volatile unsigned int *)0xDC000200u)

struct VicState {
    unsigned int irq_map_chosen;
    unsigned int def_vect_addr;     /* saved with g_vic_save, whose first word has the same address */
};

struct VicSave {
    unsigned int pad;
    unsigned int vect_addr[16];
    unsigned int vect_cntl[16];
};

extern struct VicState g_vic_state;
extern struct VicSave g_vic_save;

/* point the VIC map at the IRQ number table that follows it. */
void vic_init_irq_map(void)
{
    g_vic_state.irq_map_chosen = 0;
    g_vic_irq_map.active = g_vic_irq_map.old;
}

/* save PL190 VIC default vector, VectAddrs, and VectCntls. */
void vic_save_state(void)
{
    int i;

    g_vic_state.def_vect_addr = VIC->def_vect_addr;
    for (i = 0; i < 16; i++) {
        g_vic_save.vect_addr[i] = VIC_VECT_ADDRS[i];
        g_vic_save.vect_cntl[i] = VIC_VECT_CNTLS[i];
    }
}

/* restore PL190 VIC default vector, VectAddrs, and VectCntls. */
void vic_restore_state(void)
{
    int i;

    VIC->def_vect_addr = g_vic_state.def_vect_addr;
    for (i = 0; i < 16; i++) {
        VIC_VECT_ADDRS[i] = g_vic_save.vect_addr[i];
        VIC_VECT_CNTLS[i] = g_vic_save.vect_cntl[i];
    }
}

/* enable VIC interrupt line mapped by logical index idx. */
void vic_enable_irq(unsigned int idx)
{
    VIC->int_enable = 1U << g_vic_irq_map.active[idx];
}

/* route VIC interrupt line idx to FIQ. */
void vic_select_fiq(unsigned int idx)
{
    VIC->int_select |= 1U << g_vic_irq_map.active[idx];
}

/* route VIC interrupt line idx to IRQ (clear FIQ select bit). */
void vic_select_irq(unsigned int idx)
{
    VIC->int_select &= ~(1U << g_vic_irq_map.active[idx]);
}

/* disable VIC interrupt line mapped by logical index idx. */
void vic_disable_irq(unsigned int idx)
{
    VIC->int_enable_clear = 1U << g_vic_irq_map.active[idx];
}

/* raise interrupt line idx from software. */
void vic_softint_set(unsigned int idx)
{
    VIC->soft_int = 1U << g_vic_irq_map.active[idx];
}

/* clear a software interrupt on line idx. */
void vic_softint_clear(unsigned int idx)
{
    VIC->soft_int_clear = 1U << g_vic_irq_map.active[idx];
}

/* return hardware VIC bit number for logical index idx. */
unsigned int vic_get_irq_bit(unsigned int idx)
{
    return g_vic_irq_map.active[idx];
}

/* return mask of enabled interrupts. */
unsigned int vic_get_intenable(void)
{
    return VIC->int_enable;
}

/* enable the interrupts in mask. */
void vic_set_intenable(unsigned int mask)
{
    VIC->int_enable = mask;
}

/* mask all 32 VIC interrupt lines. */
void vic_clear_all_irqs(void)
{
    VIC->int_enable_clear = 0xFFFFFFFFU;
}

/* read the PL190 peripheral ID from its four byte registers. */
unsigned int vic_get_periph_id(void)
{
    unsigned int id3 = VIC->periph_id[3];
    unsigned int id2 = VIC->periph_id[2];
    unsigned int id1 = VIC->periph_id[1];
    unsigned int id0 = VIC->periph_id[0];

    return (id0 & 0xFFU) | (id3 << 24) | ((id2 & 0xFFU) << 16) | ((id1 & 0xFFU) << 8);
}

/* return the raw interrupt state bit of line idx, before masking. */
unsigned int vic_raw_pending(unsigned int idx)
{
    return VIC->raw_intr & (1U << g_vic_irq_map.active[idx]);
}

/* use the CX II interrupt numbers on that model; done once. */
void vic_choose_irq_map(void)
{
    if (g_vic_state.irq_map_chosen)
        return;
    g_vic_state.irq_map_chosen = 1u;
    if (is_aladdin())
        g_vic_irq_map.active = g_vic_irq_map.cx2;
}
