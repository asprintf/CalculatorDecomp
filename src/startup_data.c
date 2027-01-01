/* CFLAGS: -Os */
/* Initialised data used by the startup code: interrupt handlers, MMU sections, constructors. */

extern void irq_dispatch_nested(void);
extern void fiq_entry(void);
extern void init_auth_tables(void);
extern void init_mem_pools(void);
extern void init_tlv_cbs(void);

/* 0xA4028284: handler for each VIC interrupt number. */
void (*g_irq_handlers[32])(void) = {
    irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested,
    irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested,
    irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested,
    irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested,
    irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested, fiq_entry,
    irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested,
    irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested,
    irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested, irq_dispatch_nested,
};

/* MMU section descriptors: 1 MiB base address in the top 12 bits, then
   0xC00 = full access, 0x10 = always set, 0x8 = cacheable, 0x4 = bufferable, 0x2 = section. */
#define SECT_DEV(mb)    (((unsigned int)(mb) << 20) | 0xC12u)
#define SECT_CACHED(mb) (((unsigned int)(mb) << 20) | 0xC1Eu)
#define SECT_WT(mb)     (((unsigned int)(mb) << 20) | 0xC1Au)

/* 0xA4028A0C: sections mapped one to one on every model. */
unsigned int g_mmu_sections[80] = {
    SECT_CACHED(0x000), SECT_CACHED(0x100), SECT_CACHED(0x101), SECT_CACHED(0x102),
    SECT_CACHED(0x103), SECT_CACHED(0x104), SECT_CACHED(0x105), SECT_CACHED(0x106),
    SECT_CACHED(0x107), SECT_CACHED(0x108), SECT_CACHED(0x109), SECT_CACHED(0x10A),
    SECT_CACHED(0x10B), SECT_CACHED(0x10C), SECT_CACHED(0x10D), SECT_CACHED(0x10E),
    SECT_CACHED(0x10F), SECT_CACHED(0x110), SECT_CACHED(0x111), SECT_CACHED(0x112),
    SECT_CACHED(0x113), SECT_CACHED(0x114), SECT_CACHED(0x115), SECT_CACHED(0x116),
    SECT_CACHED(0x117), SECT_CACHED(0x118), SECT_CACHED(0x119), SECT_CACHED(0x11A),
    SECT_CACHED(0x11B), SECT_CACHED(0x11C), SECT_CACHED(0x11D), SECT_CACHED(0x11E),
    SECT_CACHED(0x11F), SECT_CACHED(0x120), SECT_CACHED(0x121), SECT_CACHED(0x122),
    SECT_CACHED(0x123), SECT_CACHED(0x124), SECT_CACHED(0x125), SECT_CACHED(0x126),
    SECT_CACHED(0x127), SECT_CACHED(0x128), SECT_CACHED(0x129), SECT_CACHED(0x12A),
    SECT_CACHED(0x12B), SECT_CACHED(0x12C), SECT_CACHED(0x12D), SECT_CACHED(0x12E),
    SECT_CACHED(0x12F), SECT_CACHED(0x130), SECT_CACHED(0x131), SECT_CACHED(0x132),
    SECT_CACHED(0x133), SECT_CACHED(0x134), SECT_CACHED(0x135), SECT_CACHED(0x136),
    SECT_CACHED(0x137), SECT_CACHED(0x138), SECT_CACHED(0x139), SECT_CACHED(0x13A),
    SECT_CACHED(0x13B), SECT_CACHED(0x13C), SECT_CACHED(0x13D), SECT_CACHED(0x13E),
    SECT_DEV(0x13F), SECT_DEV(0x8FF), SECT_DEV(0x900), SECT_DEV(0x901),
    SECT_DEV(0xA00), SECT_WT(0xA40), SECT_DEV(0xAC0), SECT_DEV(0xB00),
    SECT_DEV(0xB40), SECT_DEV(0xB80), SECT_DEV(0xBC0), SECT_DEV(0xC00),
    SECT_DEV(0xC40), SECT_DEV(0xC80), SECT_DEV(0xCC0), SECT_DEV(0xDC0),
};

/* 0xA4028B4C: extra one to one sections on the CX II. */
unsigned int g_mmu_sections_cx2[2] = {
    SECT_WT(0xA80), SECT_DEV(0xA90),
};

/* 0xA4028B54: extra one to one sections on the older models. */
unsigned int g_mmu_sections_old[12] = {
    SECT_DEV(0x810), SECT_DEV(0x811), SECT_DEV(0x812), SECT_DEV(0x813),
    SECT_DEV(0x814), SECT_DEV(0x815), SECT_DEV(0x816), SECT_DEV(0x817),
    SECT_DEV(0x818), SECT_DEV(0x819), SECT_DEV(0x81A), SECT_DEV(0x81B),
};

/* 0xA4028B84: {virtual address, section} pair used on every model. */
unsigned int g_mmu_remap[2] = { 0x18000000u, SECT_CACHED(0x11E) };

/* 0xA4028B8C: CX II: internal SRAM at address 0, over the ROM. */
unsigned int g_mmu_remap_low[2] = { 0x00000000u, SECT_CACHED(0xA40) };

/* 0xA4028B94: CX II, only when the startup option flag is set. */
unsigned int g_mmu_remap_vram[2] = { 0xA8000000u, SECT_CACHED(0xA40) };

/* 0xA4028B9C: constructors run by run_init_array. */
void (*g_init_array_start[3])(void) = { init_auth_tables, init_mem_pools, init_tlv_cbs };
