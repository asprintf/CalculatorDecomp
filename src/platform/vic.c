/* CFLAGS: -Os -fno-strict-aliasing -fstack-protector */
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
    unsigned int pad_38[50];
    unsigned int vect_addrs[16];    /* +0x100 */
    unsigned int pad_140[48];
    unsigned int vect_cntls[16];    /* +0x200 */
    unsigned int pad_240[872];
    unsigned int periph_id[4];      /* +0xFE0 */
};

#define VIC ((volatile struct VicRegs *)0xDC000000u)

struct VicSave {
    unsigned int vect_def;
    unsigned int vect_addr[16];
    unsigned int vect_cntl[16];
};

extern unsigned int g_vic_state[];
extern struct VicSave g_vic_save;

/* point the VIC map at the IRQ number table that follows it. */
void vic_init_irq_map(void)
{
    g_vic_state[0] = 0;
    g_vic_irq_map.active = g_vic_irq_map.old;
}

/* save PL190 VIC default vector, VectAddrs, and VectCntls. */
void vic_save_state(void)
{
    unsigned int off;

    g_vic_state[1] = VIC->def_vect_addr;
    for (off = 0; off < 64u; off += 4u) {
        *(unsigned int *)((unsigned char *)g_vic_save.vect_addr + off) =
            *(volatile unsigned int *)((unsigned int)VIC->vect_addrs + off);
        *(unsigned int *)((unsigned char *)g_vic_save.vect_cntl + off) =
            *(volatile unsigned int *)((unsigned int)VIC->vect_cntls + off);
    }
}

/* restore PL190 VIC default vector, VectAddrs, and VectCntls. */
void vic_restore_state(void)
{
    unsigned int off;

    VIC->def_vect_addr = g_vic_state[1];
    for (off = 0; off < 64u; off += 4u) {
        *(volatile unsigned int *)((unsigned int)VIC->vect_addrs + off) =
            *(unsigned int *)((unsigned char *)g_vic_save.vect_addr + off);
        *(volatile unsigned int *)((unsigned int)VIC->vect_cntls + off) =
            *(unsigned int *)((unsigned char *)g_vic_save.vect_cntl + off);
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
    if (g_vic_state[0])
        return;
    g_vic_state[0] = 1u;
    if (is_model_cx2())
        g_vic_irq_map.active = g_vic_irq_map.cx2;
}
