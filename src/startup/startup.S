/* BASE: 0x0000B7E0 SIZE: 0xEA0 LOADER: 0x112173F0 */
/* TI-Nspire CX II BootROM: reset entry, mode stacks, VIC/IRQ dispatch,
 * MMU L1 setup, exception handlers, and early SoC/PLL/SDRAM init. */

    .arm
    .syntax divided
    .section .text, "ax"

/* GAS 2.20 rewrites 1-reg stmdb/ldmia sp! to str/ldr; preserve ROM encoding. */
    .macro  push1 regnum
    .word   0xE92D0000 | (1 << \regnum)
    .endm
    .macro  pop1 regnum
    .word   0xE8BD0000 | (1 << \regnum)
    .endm


    .global reset_entry
    .global startup_get_boot_flag
    .global vic_set_handler
    .global vic_enable_bit
    .global vic_disable_bit
    .global vic_get_handler
    .global irq_dispatch_nested
    .global irq_dispatch_tail
    .global irq_spurious_handler
    .global runtime_init_data_bss
    .global runtime_copy_data
    .global runtime_zero_bss
    .global setup_mode_stacks
    .global early_hw_init
    .global init_icache_mmu
    .global vic_irq_stub
    .global fiq_entry
    .global vic_init_vectors
    .global cache_clean_inv_drain_b
    .global vic_enable_irq19
    .global early_platform_init
    .global detect_model_id
    .global mmu_init_tables
    .global mmu_set_l1_entry
    .global undef_entry
    .global swi_entry
    .global pabt_entry
    .global dabt_entry
    .global reserved_entry
    .global soc_init_v1
    .global soc_init_timer_v1
    .global soc_init_v2
    .global soc_init_timer_v2

/* What the start code still has to do. The boot ROM has already set up the clocks, the SDRAM and
   the pins when the boot loader starts, and the boot loader runs where it was loaded. */
    .ifdef BOOTLOADER
    .equ    COPY_DATA,  0
    .equ    INIT_SOC,   0
    .equ    COPY_IMAGE, 0
    .equ    MAP_VECTORS, 1                   /* address 0 shows the SRAM, which has the vectors */
    .equ    SRAM0_SRC,  g_image_start           /* vectors and sleep code */
    .equ    SRAM0_END,  g_sram_code_end
    .equ    IRQ_DEFAULT, irq_default_handler - 0x11200000   /* the SRAM copy at address 0 */
    .equ    SRAM1_DST,  0
    .equ    SRAM1_SRC,  0
    .equ    SRAM1_END,  0
    .equ    PATCH_SRC,  0
    .equ    PATCH_END,  0
    .equ    PATCH_DST,  0
    .else
    .equ    COPY_DATA,  1
    .equ    INIT_SOC,   1
    .equ    COPY_IMAGE, 1
    .equ    MAP_VECTORS, 0
    .equ    SRAM0_SRC,  0                       /* vectors */
    .equ    SRAM0_END,  0x100
    .equ    IRQ_DEFAULT, irq_default_handler
    .equ    SRAM1_DST,  0xA4001000
    .equ    SRAM1_SRC,  0x1000
    .equ    SRAM1_END,  0x23BC8
    .equ    PATCH_SRC,  0x23BC8
    .equ    PATCH_END,  0x23BC8
    .equ    PATCH_DST,  g_sram_bss_end
    .endif

/* linker & boot literal pool. */
.L_bss_start:        .word g_bss_start
.L_bss_end:          .word g_bss_end
.L_copy_data_flag:   .word COPY_DATA
.L_data_load_start:  .word g_data_load_start
.L_data_start:       .word g_data_start
.L_data_end:         .word g_data_end
.L_boot_flag:        .word g_boot_flag
.L_spurious_count:   .word g_spurious_irqs
.L_active_irq:       .word g_active_irq
.L_timer_hisr_stack_ptr:    .word TMD_HISR_Stack_Ptr
.L_timer_hisr_stack_size:   .word TMD_HISR_Stack_Size
.L_timer_hisr_priority:    .word TMD_HISR_Priority
.L_system_stack:         .word TCD_System_Stack
.L_stack_limit:      .word g_stack_limit
.L_svc_stack_top:    .word g_svc_stack_top
.L_sys_mode_sp:      .word g_sys_stack_top
.L_app_init_arg:     .word g_free_memory
.L_app_init_fn:      .word INC_Initialize
.L_irq_table_ptr:    .word g_irq_handlers
.L_irq_stack_top:    .word g_irq_stack_top
.L_fiq_stack_top:    .word g_fiq_stack_top
.L_abt_stack_top:    .word g_abt_stack_top
.L_und_stack_top:    .word g_und_stack_top
.L_sys_stack_base:   .word g_timer_hisr_stack
                     .word 0x00000000
.L_vic_base_pool:    .word 0xDC000000
                     .word 0xFFFFFFFF
                     .word 0x900A0000
                     .word 0x00000001
                     .word 0x00000020
.L_model_id_ptr:     .word g_model_id
                     .word MAP_VECTORS
                     .word TCD_Execute_HISR
                     .word TCD_Current_Thread
                     .word TCD_LISR_Pointers
    nop

/* reset vector entry point. */
reset_entry:
    mrc     p15, 0, r0, c1, c0, 0
    mrs     r0, cpsr
    bic     r0, r0, #0x1F
    orr     r0, r0, #0x13
    orr     r0, r0, #0xC0
    msr     cpsr_fsxc, r0
    ldr     sp, .L_svc_stack_top
    mov     r0, #0
    ldr     r1, .L_reset_8274
    str     r0, [r1]
    ldr     r1, .L_reset_8278
    str     r0, [r1]
    ldr     r0, .L_reset_2a1
    ldr     r1, .L_reset_827c
    str     r0, [r1]
    bl      early_hw_init
    bl      runtime_init_data_bss
    bl      detect_model_id
    bl      init_icache_mmu
    bl      setup_mode_stacks
    bl      vic_init_vectors
    bl      early_platform_init
    ldr     r0, .L_app_init_arg
    ldr     r3, .L_app_init_fn
    bx      r3

startup_get_boot_flag:
    ldr     r0, .L_boot_flag
    ldr     r0, [r0]
    bx      lr

vic_set_handler:
    ldr     r2, .L_irq_table_ptr
    mov     r0, r0, lsl #2
    ldr     r3, [r2, r0]
    str     r1, [r2, r0]
    mov     r0, r3
    bx      lr

vic_enable_bit:
    mov     r1, #1
    mov     r2, r1, lsl r0
    mov     r1, #0xDC000000
    str     r2, [r1, #0x10]
    bx      lr

vic_disable_bit:
    mov     r1, #1
    mov     r2, r1, lsl r0
    mov     r1, #0xDC000000
    str     r2, [r1, #0x14]
    bx      lr

vic_get_handler:
    ldr     r1, .L_irq_table_ptr
    mov     r0, r0, lsl #2
    ldr     r0, [r1, r0]
    bx      lr

irq_dispatch_nested:
    mov     r4, lr
    mrs     r2, cpsr
    orr     r2, r2, #0xC0
    msr     cpsr_fsxc, r2
    bl      TCT_Interrupt_Context_Save
    mrs     r2, cpsr
    bic     r2, r2, #0x40
    msr     cpsr_fsxc, r2
    bl      TCC_Dispatch_LISR
    push1   0  /* r0 */
    mov     r0, #0xDC000000
    str     r0, [r0, #0x30]
    pop1    0  /* r0 */
    b       TCT_Interrupt_Context_Restore

irq_dispatch_tail:
    stmdb   sp!, {ip, lr}
    bl      TCC_Dispatch_LISR
    ldmia   sp!, {ip, lr}
    ldr     r0, .L_execute_hisr
    ldr     r0, [r0]
    cmp     r0, #0
    beq     1f
    ldr     r1, .L_current_thread
    ldr     r1, [r1]
    cmp     r0, r1
    beq     1f
    mov     r4, lr
    bl      TCT_Interrupt_Context_Save
    push1   0  /* r0 */
    mov     r0, #0xDC000000
    str     r0, [r0, #0x30]
    pop1    0  /* r0 */
    b       TCT_Interrupt_Context_Restore
1:  push1   0  /* r0 */
    mov     r0, #0xDC000000
    str     r0, [r0, #0x30]
    pop1    0  /* r0 */
    ldmia   sp!, {r0-r5}
    push1   14  /* lr */
    ldmia   sp!, {pc}^

irq_spurious_handler:
    ldr     r0, .L_spurious_count
    ldr     r1, [r0]
    add     r1, r1, #1
    str     r1, [r0]
    push1   0  /* r0 */
    mov     r0, #0xDC000000
    str     r0, [r0, #0x30]
    pop1    0  /* r0 */
    ldmia   sp!, {r0-r5}
    push1   14  /* lr */
    ldmia   sp!, {pc}^

runtime_init_data_bss:
    mov     ip, lr
    bl      runtime_copy_data
    bl      runtime_zero_bss
    bx      ip

runtime_copy_data:
    ldr     r0, .L_copy_data_flag
    cmp     r0, #1
    bne     2f
    ldr     r0, .L_data_load_start
    ldr     r1, .L_data_start
    ldr     r2, .L_data_end
1:  cmp     r1, r2
    ldrcc   r3, [r0], #4
    strcc   r3, [r1], #4
    bcc     1b
2:  bx      lr

runtime_zero_bss:
    ldr     r0, .L_bss_start
    ldr     r1, .L_bss_end
    mov     r2, #0
1:  cmp     r0, r1
    strne   r2, [r0], #4
    bne     1b
    bx      lr

setup_mode_stacks:
    mov     r0, #1
    ldr     r1, .L_boot_flag
    str     r0, [r1]
    ldr     r2, .L_system_stack
    str     sp, [r2]
    sub     r1, sp, #0x400
    bic     r1, r1, #3
    mov     sl, r1
    ldr     r2, .L_stack_limit
    str     r1, [r2]
    mrs     r0, cpsr
    bic     r0, r0, #0x1F
    orr     r1, r0, #0x12           /* IRQ */
    msr     cpsr_fsxc, r1
    ldr     sp, .L_irq_stack_top
    orr     r1, r0, #0x11           /* FIQ */
    msr     cpsr_fsxc, r1
    ldr     sp, .L_fiq_stack_top
    orr     r1, r0, #0x17           /* ABT */
    msr     cpsr_fsxc, r1
    ldr     sp, .L_abt_stack_top
    orr     r1, r0, #0x1B           /* UND */
    msr     cpsr_fsxc, r1
    ldr     sp, .L_und_stack_top
    orr     r1, r0, #0x1F           /* SYS */
    msr     cpsr_fsxc, r1
    ldr     sp, .L_sys_mode_sp
    orr     r1, r0, #0x13           /* SVC */
    msr     cpsr_fsxc, r1
    ldr     r0, .L_sys_stack_base
    ldr     r1, .L_timer_hisr_stack_ptr
    str     r0, [r1]
    mov     r0, #0x400
    ldr     r1, .L_timer_hisr_stack_size
    str     r0, [r1]
    mov     r0, #2
    ldr     r1, .L_timer_hisr_priority
    str     r0, [r1]
    bx      lr

early_hw_init:
    mov     r3, lr
    bl      detect_model_id
    ldr     r0, .L_gpio_154
    ldr     r1, [r0]
    orr     r1, r1, #2
    str     r1, [r0]
    ldr     r0, .L_gpio_150
    mov     r1, #0xFD
    str     r1, [r0]
    ldr     r1, .L_model_id_ptr
    ldr     r1, [r1]
    ldr     r0, .L_model_cx2
    teq     r1, r0
    beq     1f
    bl      soc_init_v1
    b       2f
1:  bl      soc_init_v2
2:  bx      r3

init_icache_mmu:
    mov     ip, lr
    mrc     p15, 0, r1, c1, c0, 0
    orr     r1, r1, #0x1000
    nop
    mcr     p15, 0, r1, c1, c0, 0
    bl      mmu_init_tables
    bx      ip

/* VIC IRQ dispatch stub. */
vic_irq_stub:
    sub     lr, lr, #4
    mov     r1, #0xDC000000
    b       1f
    b       3f
1:  ldr     r2, [r1]
    tst     r2, #0x80000
    movne   r0, #19
    bne     2f
    mov     r3, #1
    mov     r0, #0
4:  tst     r2, r3
    bne     2f
    add     r0, r0, #1
    mov     r3, r3, lsl #1
    b       4b
2:  ldr     r1, .L_active_irq
    str     r0, [r1]
3:  ldr     r1, .L_irq_table_ptr
    ldr     pc, [r1, r0, lsl #2]

/* FIQ vector entry. */
fiq_entry:
    mrs     r0, cpsr
    orr     r0, r0, #0xC0
    msr     cpsr_fsxc, r0
    b       TMT_Timer_Interrupt

vic_init_vectors:
    push1   14  /* lr */
    mov     r0, #0xDC000000
    mvn     r1, #0
    str     r1, [r0, #0x14]
    ldr     r1, .L_vic_irq_stub_addr
    str     r1, [r0, #0x34]
    str     r1, [r0, #0x30]
    bleq    vic_enable_irq19
    push1   3  /* r3 */
    ldr     r0, .L_sram_vec_dst
    ldr     r1, .L_rom_vec_src
    ldr     r2, .L_rom_vec_end
1:  cmp     r1, r2
    ldrcc   r3, [r1], #4
    strcc   r3, [r0], #4
    bcc     1b
    pop1    3  /* r3 */
    bl      cache_clean_inv_drain_b
    pop1    14  /* lr */
    bx      lr

cache_clean_inv_drain_b:
    push1   0  /* r0 */
1:  mrc     p15, 0, pc, c7, c14, 3
    bne     1b
    mov     r0, #0
    mcr     p15, 0, r0, c7, c10, 4
    mov     r0, #0
    mcr     p15, 0, r0, c7, c5, 0
    pop1    0  /* r0 */
    bx      lr

vic_enable_irq19:
    stmdb   sp!, {r0-r5}
    mov     r0, #0xDC000000
    mov     r1, #0x300
    mov     r3, #1
    mov     r4, #19
    add     r2, r1, r4, lsl #2
    str     r3, [r0, r2]
    ldmia   sp!, {r0-r5}
    bx      lr

early_platform_init:
    push1   14  /* lr */
    ldr     r1, .L_model_id_ptr
    ldr     r1, [r1]
    ldr     r0, .L_model_cx2
    teq     r1, r0
    beq     1f
    bl      soc_init_timer_v1
    b       2f
1:  bl      soc_init_timer_v2
2:  pop1    14  /* lr */
    bx      lr

detect_model_id:
    ldr     r1, .L_misc_base
    ldr     r0, [r1]
    mvn     r1, #0xFF000000
    and     r0, r0, r1
    ldr     r1, .L_model_id_ptr
    str     r0, [r1]
    bx      lr

.L_reset_8274:       .word g_abort_resume_list
.L_reset_8278:       .word g_abort_resume_enabled
.L_reset_2a1:        .word 0x000002A1
.L_reset_827c:       .word g_abort_resume_ctx
.L_execute_hisr:      .word TCD_Execute_HISR
.L_current_thread:      .word TCD_Current_Thread
.L_gpio_154:         .word 0x90000154
.L_gpio_150:         .word 0x90000150
.L_model_cx2:        .word 0x00000202
.L_vic_irq_stub_addr:.word vic_irq_stub
.L_sram_vec_dst:     .word g_sram_base
.L_rom_vec_src:      .word SRAM0_SRC
.L_rom_vec_end:      .word SRAM0_END
.L_misc_base:        .word 0x900A0000
    nop
    nop
    nop

/* MMU table constants/scratch. */
    .word   0x00000032
    .word   0x00100000
    .word   0x00000003
    .word   0x00001007
.L_mmu_model_id:     .word g_model_id
.L_mmu_vectors_flag: .word MAP_VECTORS
    nop
    nop

/* initialize L1 section table and enable MMU. */
mmu_init_tables:
    stmdb   sp!, {r0-r4, lr}
    ldr     r0, .L_mmu_l1_addr
    mov     r1, #0x32
    mov     r4, #0x100000
    mov     r3, #0x32
1:  mov     r2, r1
    bl      mmu_set_l1_entry
    add     r1, r1, r4
    cmp     r1, r3
    bne     1b

    ldr     r4, .L_mmu_tbl1_s
    ldr     r3, .L_mmu_tbl1_e
    b       3f
2:  ldr     r1, [r4], #4
    mov     r2, r1
    bl      mmu_set_l1_entry
3:  cmp     r4, r3
    bne     2b

    ldr     r4, .L_mmu_tbl2_s
    ldr     r3, .L_mmu_tbl2_e
    b       5f
4:  ldr     r1, [r4], #4
    ldr     r2, [r4], #4
    bl      mmu_set_l1_entry
5:  cmp     r4, r3
    bne     4b

    ldr     r1, .L_mmu_model_id
    ldr     r1, [r1]
    ldr     r0, .L_mmu_model_cx2
    teq     r1, r0
    ldr     r0, .L_mmu_l1_addr
    bne     10f

    ldr     r4, .L_mmu_v2a_s
    ldr     r3, .L_mmu_v2a_e
    b       7f
6:  ldr     r1, [r4], #4
    mov     r2, r1
    bl      mmu_set_l1_entry
7:  cmp     r4, r3
    bne     6b

    ldr     r4, .L_mmu_v2b_s
    ldr     r3, .L_mmu_v2b_e
    b       9f
8:  ldr     r1, [r4], #4
    ldr     r2, [r4], #4
    bl      mmu_set_l1_entry
9:  cmp     r4, r3
    bne     8b

    ldr     r1, .L_mmu_opt_flag
    cmp     r1, #1
    bne     14f
    ldr     r4, .L_mmu_v2c_s
    ldr     r3, .L_mmu_v2c_e
    b       16f
15: ldr     r1, [r4], #4
    ldr     r2, [r4], #4
    bl      mmu_set_l1_entry
16: cmp     r4, r3
    bne     15b
    b       14f

10: ldr     r4, .L_mmu_v1a_s
    ldr     r3, .L_mmu_v1a_e
    b       12f
11: ldr     r1, [r4], #4
    mov     r2, r1
    bl      mmu_set_l1_entry
12: cmp     r4, r3
    bne     11b

    ldr     r4, .L_mmu_v1b_s
    ldr     r3, .L_mmu_v1b_e
    b       13f
17: ldr     r1, [r4], #4
    ldr     r2, [r4], #4
    bl      mmu_set_l1_entry
13: cmp     r4, r3
    bne     17b

14: ldr     r1, .L_mmu_vectors_flag
    cmp     r1, #1
    bne     18f
    ldr     r4, .L_mmu_sec_attr
    ldr     r1, .L_mmu_sec_base
    orr     r4, r4, r1
    str     r4, [r0]
18: bl      cache_clean_inv_drain_b
    mcr     p15, 0, r0, c2, cr0, 0
    mov     r2, #3
    mcr     p15, 0, r2, c3, cr0, 0
    mrc     p15, 0, r2, c1, c0, 0
    ldr     r1, .L_cp15_bic
    bic     r2, r2, r1
    ldr     r1, .L_cp15_orr
    orr     r2, r2, r1
    mcr     p15, 0, r2, c1, cr0, 0
    nop
    nop
    nop
    ldmia   sp!, {r0-r4, lr}
    bx      lr

mmu_set_l1_entry:
    push1   4  /* r4 */
    mov     r4, r1, lsr #20
    mov     r4, r4, lsl #2
    add     r4, r0, r4
    str     r2, [r4]
    pop1    4  /* r4 */
    bx      lr

.L_mmu_l1_addr:      .word g_mmu_l1_table
.L_mmu_tbl1_s:       .word g_mmu_sections
.L_mmu_tbl1_e:       .word g_mmu_sections_cx2
.L_mmu_tbl2_s:       .word g_mmu_remap
.L_mmu_tbl2_e:       .word g_mmu_remap_low
.L_mmu_model_cx2:    .word 0x00000202
.L_mmu_v2a_s:        .word g_mmu_sections_cx2
.L_mmu_v2a_e:        .word g_mmu_sections_old
.L_mmu_v2b_s:        .word g_mmu_remap_low
.L_mmu_v2b_e:        .word g_mmu_remap_vram
.L_mmu_opt_flag:     .word 0x00000000
.L_mmu_v2c_s:        .word g_mmu_remap_vram
.L_mmu_v2c_e:        .word g_mmu_remap_end
.L_mmu_v1a_s:        .word g_mmu_sections_old
.L_mmu_v1a_e:        .word g_mmu_remap
.L_mmu_v1b_s:        .word g_mmu_remap_end
.L_mmu_v1b_e:        .word g_mmu_remap_end
.L_mmu_sec_attr:     .word 0x00000C12
.L_mmu_sec_base:     .word g_sram_base
.L_cp15_bic:         .word 0xFFFA1F07
.L_cp15_orr:         .word 0x00001007
    nop
    nop
    .word   g_exc_pc
    .word   g_exc_caller
    .word   g_exc_lr
    .word   g_exc_far
    .word   g_exc_dfsr
    nop
    nop
    nop

/* Undefined Instruction handler. */
undef_entry:
    stmdb   sp!, {r0-r12, lr}
    sub     r0, lr, #4
    ldr     r1, .L_exc_pc
    str     r0, [r1]
    mrs     r2, cpsr
    bic     r0, r2, #0x1F
    orr     r0, r0, #0x13
    msr     cpsr_fc, r0
    ldr     r0, [fp]
    sub     r0, r0, #4
    ldr     r1, .L_exc_caller
    str     r0, [r1]
    msr     cpsr_fc, r2
    mov     r0, #9
    b       fatal_error_handler

/* SWI handler. */
swi_entry:
    stmdb   sp!, {r0-r12, lr}
    sub     r0, lr, #4
    ldr     r1, .L_exc_pc
    str     r0, [r1]
    mrs     r2, cpsr
    bic     r0, r2, #0x1F
    orr     r0, r0, #0x13
    msr     cpsr_fc, r0
    ldr     r0, [fp]
    sub     r0, r0, #4
    ldr     r1, .L_exc_caller
    str     r0, [r1]
    msr     cpsr_fc, r2
    mov     r0, #10
    b       fatal_error_handler

/* Prefetch Abort handler. */
pabt_entry:
    stmdb   sp!, {r0-r12, lr}
    sub     r0, lr, #4
    ldr     r1, .L_exc_pc
    str     r0, [r1]
    mrs     r2, cpsr
    bic     r0, r2, #0x1F
    orr     r0, r0, #0x13
    msr     cpsr_fc, r0
    ldr     r0, [fp]
    sub     r0, r0, #4
    ldr     r1, .L_exc_caller
    str     r0, [r1]
    msr     cpsr_fc, r2
    mov     r0, #11
    b       fatal_error_handler

/* Data Abort handler (handles probe hook at 0x17FFFxxx). */
dabt_entry:
    stmdb   sp!, {r0-r3}
    mov     r0, lr
    mrc     p15, 0, r1, c5, c0, 0
    mrc     p15, 0, r2, c6, c0, 0
    ldr     r3, .L_dabt_lr
    str     r0, [r3]
    ldr     r3, .L_dabt_dfsr
    str     r1, [r3]
    ldr     r3, .L_dabt_far
    str     r2, [r3]
    and     r1, r1, #0x0D
    cmp     r1, #0x09
    bne     2f
    ldr     r0, .L_far_mask
    and     r2, r2, r0
    ldr     r0, .L_far_match
    cmp     r0, r2
    bne     2f
    ldr     r2, .L_dabt_flag
    ldr     r2, [r2]
    cmp     r2, #0
    beq     2f
    ldr     r3, .L_dabt_list
    ldr     r0, [r3]
    cmp     r0, #0
    beq     2f
    add     r0, r0, #4
    ldr     r3, .L_dabt_spsr
    ldr     r1, [r3]
    cmp     r1, #0
    bne     1f
    mrs     r1, spsr
    str     r1, [r3]
1:  mrs     r1, spsr
    bic     r1, r1, #0x1F
    orr     r1, r1, #0xD3
    msr     spsr_fc, r1
    ldr     r3, .L_dabt_list
    ldr     r1, [r3]
    ldr     r1, [r1]
    str     r1, [r3]
    ldr     r1, .L_dabt_ctx
    ldr     r1, [r1]
    add     sp, sp, #16
    push1   2  /* r2 */
    ldmia   sp!, {pc}^
2:  ldmia   sp!, {r0-r3}
    stmdb   sp!, {r0-r12, lr}
    mov     r0, #13
    b       fatal_error_handler
    ldmia   sp!, {r0-r3}
    sub     lr, lr, #4
    push1   14  /* lr */
    ldmia   sp!, {pc}^

/* Reserved vector handler. */
reserved_entry:
    stmdb   sp!, {r0-r12, lr}
    sub     r0, lr, #4
    ldr     r1, .L_exc_pc
    str     r0, [r1]
    mrs     r2, cpsr
    bic     r0, r2, #0x1F
    orr     r0, r0, #0x13
    msr     cpsr_fc, r0
    ldr     r0, [fp]
    sub     r0, r0, #4
    ldr     r1, .L_exc_caller
    str     r0, [r1]
    msr     cpsr_fc, r2
    mov     r0, #12
    b       fatal_error_handler

.L_exc_pc:           .word g_exc_pc
.L_exc_caller:       .word g_exc_caller
.L_dabt_lr:          .word g_exc_lr
.L_dabt_dfsr:        .word g_exc_dfsr
.L_dabt_far:         .word g_exc_far
.L_far_mask:         .word 0xFFFFF000
.L_far_match:        .word 0x17FFF000
.L_dabt_flag:        .word g_abort_resume_enabled
.L_dabt_list:        .word g_abort_resume_list
.L_dabt_spsr:        .word g_abort_resume_spsr
.L_dabt_ctx:         .word g_abort_resume_ctx
    nop
    nop
    nop

/* v1 hardware init tables. */
.L_v1_init_flag:     .word INIT_SOC
.L_v1_gpio_tbl:
    .word 0x90000014, 0x00000060
    .word 0x90000054, 0x00000003
    .word 0x90000094, 0x00000080
    .word 0x900000D4, 0x00000002
    .word 0x90000154, 0x00000002
    .word 0x90000010, 0x0000009F
    .word 0x90000050, 0x00000021
    .word 0x90000090, 0x0000001F
    .word 0x900000D0, 0x000000F9
    .word 0x90000150, 0x000000FD
    .word 0x00000000, 0x00000000
.L_v1_spi_tbl:
    .word 0xB8001014, 0x0002B3FF
    .word 0xB8001018, 0x00000001
    .word 0xB8001010, 0x00400000
    .word 0xB8001010, 0x01400000
    .word 0x00000000, 0x00000000

/* v1 SoC/ADC/GPIO/SDRAM init. */
soc_init_v1:
    mov     ip, lr
    ldr     r1, .L_v1_init_flag
    cmp     r1, #1
    bne     1f
    ldr     r1, .L_v1_adc_base
    ldr     r0, [r1, #0x18]
    bic     r0, r0, #0x200000
    str     r0, [r1, #0x18]
    ldr     r0, .L_v1_ddr_004
    mov     r1, #4
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_018
    mov     r1, #0
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_104
    mov     r1, #3
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_028
    mov     r1, #21
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_02c
    ldr     r1, .L_v1_ddr_02c_v
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_030
    mov     r1, #21
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_00c
    ldr     r1, .L_v1_ddr_00c_v
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_200
    ldr     r1, .L_v1_ddr_200_v
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_008
    mov     r1, #0xC0000
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_008
    mov     r1, #0
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_008
    mov     r1, #0x40000
    str     r1, [r0]
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_008
    ldr     r1, .L_v1_ddr_008_v
    str     r1, [r0]
    ldr     r0, .L_v1_ddr_004
    mov     r1, #0
    str     r1, [r0]
    ldr     r0, .L_v1_adc_base
    ldr     r1, [r0]
    ldr     r0, .L_v1_adc_bic
    bic     r1, r1, r0
    ldr     r0, .L_v1_adc_orr
    orr     r1, r1, r0
    ldr     r0, .L_v1_adc_base
    str     r1, [r0]
    mov     r1, #0xDC000000
    mov     r0, #0x8000
    str     r0, [r1, #0x10]
    ldr     r1, .L_v1_tmr2_base
    mov     r0, #1
    str     r0, [r1, #0x0C]
    ldr     r1, .L_v1_adc_base
    mov     r0, #0x3F
    str     r0, [r1, #0x14]
    ldr     r0, .L_v1_adc_00c
    mov     r1, #4
    str     r1, [r0]
    mov     r0, #0
    mcr     p15, 0, r0, c7, c0, 4
    ldr     r1, .L_v1_adc_base
    mov     r0, #0x3F
    str     r0, [r1, #0x14]
    mov     r1, #0xDC000000
    mov     r0, #0x8000
    str     r0, [r1, #0x14]
1:  ldr     r0, .L_v1_zi_s
    ldr     r1, .L_v1_zi_e
    mov     r2, #0
2:  cmp     r0, r1
    beq     3f
    stmia   r0!, {r2}
    b       2b
3:  ldr     r1, .L_v1_init_flag
    cmp     r1, #1
    bne     9f
    ldr     r0, .L_v1_fb_base
    ldr     r1, [r0]
    ldr     r2, [r0, #4]
    ldr     r0, .L_v1_fb_magic
    cmp     r1, r0
    cmpeq   r2, #1
    beq     6f
    ldr     r2, .L_v1_tbl_d1e0
4:  ldmia   r2!, {r0, r1}
    cmp     r0, #0
    beq     5f
    str     r1, [r0]
    b       4b
.L_v1_tbl_d1e0:      .word soc_init_tbl_d1e0
5:  ldr     r2, .L_v1_tbl_gpio
7:  ldmia   r2!, {r0, r1}
    cmp     r0, #0
    beq     6f
    str     r1, [r0]
    b       7b
.L_v1_tbl_gpio:      .word .L_v1_gpio_tbl
6:  ldr     r2, .L_v1_tbl_d2b0
8:  ldmia   r2!, {r0, r1}
    cmp     r0, #0
    beq     10f
    str     r1, [r0]
    b       8b
.L_v1_tbl_d2b0:      .word soc_init_tbl_d2b0
10: ldr     r2, .L_v1_tbl_spi
11: ldmia   r2!, {r0, r1}
    cmp     r0, #0
    beq     9f
    str     r1, [r0]
    b       11b
.L_v1_tbl_spi:       .word .L_v1_spi_tbl
9:  bx      ip

/* configure SP804 timer2 and enable VIC IRQ 19. */
soc_init_timer_v1:
    push1   14  /* lr */
    ldr     r0, .L_v1_misc_base
    ldr     r1, [r0, #4]
    orr     r1, r1, #0x300
    str     r1, [r0, #4]
    ldr     r0, .L_v1_tmr2_base
    mov     r1, #10
    str     r1, [r0, #0x80]
    mov     r1, #0
    str     r1, [r0, #0x28]
    ldr     r1, .L_v1_tmr2_reload
    str     r1, [r0, #0x20]
    mov     r1, #0x80
    str     r1, [r0, #0x28]
    mov     r1, #0x66
    str     r1, [r0, #0x08]
    mov     r1, #20
    str     r1, [r0]
    ldr     r1, [r0, #0x08]
    orr     r1, r1, #0x80
    str     r1, [r0, #0x08]
    mov     r0, #0xDC000000
    mov     r1, #0x80000
    str     r1, [r0, #0x10]
    pop1    14  /* lr */
    bx      lr

.L_v1_adc_base:      .word 0x900B0000
.L_v1_ddr_004:       .word 0x8FFF0004
.L_v1_ddr_018:       .word 0x8FFF0018
.L_v1_ddr_104:       .word 0x8FFF0104
.L_v1_ddr_028:       .word 0x8FFF0028
.L_v1_ddr_02c:       .word 0x8FFF002C
.L_v1_ddr_02c_v:     .word 0x000001F2
.L_v1_ddr_030:       .word 0x8FFF0030
.L_v1_ddr_00c:       .word 0x8FFF000C
.L_v1_ddr_00c_v:     .word 0x00018011
.L_v1_ddr_200:       .word 0x8FFF0200
.L_v1_ddr_200_v:     .word 0x000110FE
.L_v1_ddr_008:       .word 0x8FFF0008
.L_v1_ddr_008_v:     .word 0x00080033
.L_v1_adc_bic:       .word 0x001FF0FF
.L_v1_adc_orr:       .word 0x00101004
.L_v1_tmr2_base:     .word 0x900D0000
.L_v1_adc_00c:       .word 0x900B000C
.L_v1_zi_s:          .word g_sram_bss_start
.L_v1_zi_e:          .word g_sram_bss_end
.L_v1_fb_base:       .word 0x90030000
.L_v1_fb_magic:      .word 0xB1A7E3B1
.L_v1_misc_base:     .word 0x900A0000
.L_v1_tmr2_reload:   .word 0x0000FFFF
    nop
    nop
    nop

/* v2 (CX II) hardware init tables. */
.L_v2_init_flag:     .word INIT_SOC
.L_v2_gpio_tbl:
    .word 0x90000010, 0x000000FF
    .word 0x90000050, 0x000000FF
    .word 0x90000090, 0x000000DF
    .word 0x900000D0, 0x0000003D
    .word 0x90000150, 0x00000000
    .word 0x90000094, 0x00000000
    .word 0x900000D4, 0x00000002
    .word 0x90000154, 0x00000000
    .word 0x00000000, 0x00000000
.L_v2_pmu_tbl:
    .word 0x90140800, 0x0000000A
    .word 0x00000000, 0x00000000

/* v2 (CX II) SoC/VIC/SRAM/GPIO init. */
soc_init_v2:
    mov     ip, lr
    mov     r0, #0xDC000000
    mvn     r1, #0
    str     r1, [r0, #0x14]
    ldr     r1, .L_v2_vic_stub
    str     r1, [r0, #0x34]
    ldr     r1, .L_v2_vic_def
    str     r1, [r0, #0x13C]
    mov     r1, #0x2F
    str     r1, [r0, #0x23C]
    ldr     r0, .L_v2_misc_4
    ldr     r0, [r0]
    tst     r0, #0x40000
    bne     2f
    ldr     r0, .L_v2_ov_src
    ldr     r1, .L_v2_ov_end
    cmp     r0, r1
    beq     2f
    push1   3  /* r3 */
    ldr     r0, .L_v2_ov_dst
    ldr     r1, .L_v2_ov_src
    ldr     r2, .L_v2_ov_end
1:  cmp     r1, r2
    ldrcc   r3, [r1], #4
    strcc   r3, [r0], #4
    bcc     1b
    pop1    3  /* r3 */
    ldr     r0, .L_v2_ov_dst
    blx     r0
2:  ldr     r0, .L_v2_copy_flag
    cmp     r0, #1
    bne     5f
    push1   3  /* r3 */
    ldr     r0, .L_v2_sram0_dst
    ldr     r1, .L_v2_sram0_src
    ldr     r2, .L_v2_sram0_end
3:  cmp     r1, r2
    ldrcc   r3, [r1], #4
    strcc   r3, [r0], #4
    bcc     3b
    pop1    3  /* r3 */
    push1   3  /* r3 */
    ldr     r0, .L_v2_sram1_dst
    ldr     r1, .L_v2_sram1_src
    ldr     r2, .L_v2_sram1_end
4:  cmp     r1, r2
    ldrcc   r3, [r1], #4
    strcc   r3, [r0], #4
    bcc     4b
    pop1    3  /* r3 */
5:  ldr     r0, .L_v2_zi_s
    ldr     r1, .L_v2_zi_e
    mov     r2, #0
6:  cmp     r0, r1
    beq     7f
    stmia   r0!, {r2}
    b       6b
7:  ldr     r1, .L_v2_init_flag
    cmp     r1, #1
    bne     12f
    ldr     r0, .L_v2_fb_base
    ldr     r1, [r0]
    ldr     r2, [r0, #4]
    ldr     r0, .L_v2_fb_magic
    cmp     r1, r0
    cmpeq   r2, #1
    beq     9f
    ldr     r2, .L_v2_tbl_d1e0
8:  ldmia   r2!, {r0, r1}
    cmp     r0, #0
    beq     10f
    str     r1, [r0]
    b       8b
.L_v2_tbl_d1e0:      .word soc_init_tbl_d1e0
10: ldr     r2, .L_v2_tbl_gpio
11: ldmia   r2!, {r0, r1}
    cmp     r0, #0
    beq     9f
    str     r1, [r0]
    b       11b
.L_v2_tbl_gpio:      .word .L_v2_gpio_tbl
9:  ldr     r2, .L_v2_tbl_d2b0
13: ldmia   r2!, {r0, r1}
    cmp     r0, #0
    beq     14f
    str     r1, [r0]
    b       13b
.L_v2_tbl_d2b0:      .word soc_init_tbl_d2b0
14: ldr     r2, .L_v2_tbl_pmu
15: ldmia   r2!, {r0, r1}
    cmp     r0, #0
    beq     12f
    str     r1, [r0]
    b       15b
.L_v2_tbl_pmu:       .word .L_v2_pmu_tbl
12: bx      ip

soc_init_timer_v2:
    push1   14  /* lr */
    bl      soc_init_timer_v1
    pop1    14  /* lr */
    bx      lr

.L_v2_vic_stub:      .word vic_irq_stub
.L_v2_vic_def:       .word IRQ_DEFAULT
.L_v2_misc_4:        .word 0x900A0004
.L_v2_ov_src:        .word PATCH_SRC
.L_v2_ov_end:        .word PATCH_END
.L_v2_ov_dst:        .word PATCH_DST
.L_v2_copy_flag:     .word COPY_IMAGE
.L_v2_sram0_dst:     .word g_sram_base
.L_v2_sram0_src:     .word SRAM0_SRC
.L_v2_sram0_end:     .word SRAM0_END
.L_v2_sram1_dst:     .word SRAM1_DST
.L_v2_sram1_src:     .word SRAM1_SRC
.L_v2_sram1_end:     .word SRAM1_END
.L_v2_zi_s:          .word g_sram_bss_start
.L_v2_zi_e:          .word g_sram_bss_end
.L_v2_fb_base:       .word 0x90030000
.L_v2_fb_magic:      .word 0xB1A7E3B1
