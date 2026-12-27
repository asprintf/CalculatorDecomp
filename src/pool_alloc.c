/* Range-based partition pool wrappers with dynamic fallback (0x0001379C..0x00013A30). */

struct PoolRange {
    unsigned int pool;
    unsigned int start;
    unsigned int end;
    unsigned int rsvd;
    unsigned int limit;
};

struct PoolRangeTable {
    int count;
    struct PoolRange entries[1];
};

extern struct PoolRangeTable g_range_tbl_ed80;
extern unsigned int g_pool_8488;
extern int Part_Allocate(unsigned int pool, unsigned int *out, unsigned int suspend);
extern int Part_Deallocate(void *block);
extern int Dyn_Allocate(unsigned int pool, unsigned int *out, unsigned int size, unsigned int suspend);
extern unsigned int *get_var_cc5c_addr(void);
extern void fatal_error_handler(int code);

/* 0x000139B0: allocate from first matching pool in g_range_tbl_ed80. */
void *pool_alloc_from_ranges(unsigned int size)
{
    unsigned int s = size;
    int i;
    unsigned int out;

    if (g_range_tbl_ed80.count == 0)
        return (void *)0;
    for (i = 0; i < g_range_tbl_ed80.count; i++) {
        if (s <= g_range_tbl_ed80.entries[i].limit) {
            if (Part_Allocate(g_range_tbl_ed80.entries[i].pool, &out, 0u) == 0)
                return (void *)out;
        }
    }
    return (void *)0;
}

/* 0x0001379C: allocate bytes from pool table or fallback pool g_pool_8488. */
unsigned int pool_alloc_or_fallback(int size)
{
    unsigned int p;
    unsigned int out;
    int r;

    if (size <= 0)
        return 0u;
    p = (unsigned int)pool_alloc_from_ranges((unsigned int)size);
    if (p != 0u)
        return p;
    r = Dyn_Allocate(g_pool_8488, &out, (unsigned int)size, 0u);
    if (r == 0)
        return out;
    switch (r) {
    case -22:
        *get_var_cc5c_addr() = 12u;
        return 0u;
    case 0:
        return 0u;
    case -32:
        *get_var_cc5c_addr() = 12u;
        return 0u;
    default:
        fatal_error_handler(r);
        return 0u;
    }
}

/* 0x0001389C: look up addr in g_range_tbl_ed80 and verify threshold min_val. */
int pool_check_range_min(unsigned int addr, unsigned int min_val)
{
    int count = g_range_tbl_ed80.count;
    int i;

    if (count == 0)
        return -9601;
    for (i = 0; i < count; i++) {
        if (g_range_tbl_ed80.entries[i].start <= addr
            && addr < g_range_tbl_ed80.entries[i].end)
            return g_range_tbl_ed80.entries[i].limit < min_val ? -9603 : 0;
    }
    return -9602;
}

/* 0x00013A30: look up addr in g_range_tbl_ed80 and invoke Part_Deallocate. */
int pool_free_by_range(unsigned int addr)
{
    int count = g_range_tbl_ed80.count;
    int i;

    if (count == 0)
        return -9601;
    for (i = 0; i < count; i++) {
        if (g_range_tbl_ed80.entries[i].start <= addr
            && addr < g_range_tbl_ed80.entries[i].end) {
            Part_Deallocate((void *)addr);
            return 0;
        }
    }
    return -9602;
}
