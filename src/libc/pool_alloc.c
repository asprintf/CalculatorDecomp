/* CFLAGS: -O2 */
/* Partition pools by address range, with a dynamic memory fallback. */

#include "libc.h"
#include "fatal_err.h"
#include "nucleus/nucleus.h"
#include "sys_stubs.h"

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
extern unsigned int g_sysmem_pool_ptr;

void *pool_alloc_from_ranges(unsigned int size);

/* call DMC_Deallocate_Memory(p) if p and pool_free_by_range(p) are non-zero. */
void dmc_free_if_in_pool(void *p)
{
    if (p && pool_free_by_range((unsigned int)p))
        DMC_Deallocate_Memory(p);
}

/* set the pool used when no range matches. */
void pool_set_fallback(unsigned int pool)
{
    if (pool)
        g_sysmem_pool_ptr = pool;
}

/* allocate bytes from pool table or fallback pool g_sysmem_pool_ptr. */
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
    r = DMC_Allocate_Memory((unsigned int *)g_sysmem_pool_ptr, &out, (unsigned int)size, 0u);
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

/* register a partition pool that serves requests of up to limit bytes. */
int pool_add_range(unsigned int pool, unsigned char *start, unsigned int size, unsigned int limit)
{
    int n;

    if (pool == 0 || start == 0 || size == 0)
        return -13;
    n = g_range_tbl_ed80.count;
    if (n > 9 || limit == 0)
        return -13;
    g_range_tbl_ed80.entries[n].pool = pool;
    g_range_tbl_ed80.entries[n].start = (unsigned int)start;
    g_range_tbl_ed80.entries[n].end = (unsigned int)start + size;
    g_range_tbl_ed80.entries[n].rsvd = size;
    g_range_tbl_ed80.entries[n].limit = limit;
    g_range_tbl_ed80.count = n + 1;
    return 0;
}

/* look up addr in g_range_tbl_ed80 and verify threshold min_val. */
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

/* allocate from first matching pool in g_range_tbl_ed80. */
void *pool_alloc_from_ranges(unsigned int size)
{
    unsigned int s = size;
    int i;
    void *out;

    if (g_range_tbl_ed80.count == 0)
        return (void *)0;
    for (i = 0; i < g_range_tbl_ed80.count; i++) {
        if (s <= g_range_tbl_ed80.entries[i].limit) {
            if (PMC_Allocate_Partition((unsigned char *)g_range_tbl_ed80.entries[i].pool, &out, 0) == 0)
                return out;
        }
    }
    return (void *)0;
}

/* look up addr in g_range_tbl_ed80 and invoke PMC_Deallocate_Partition. */
int pool_free_by_range(unsigned int addr)
{
    int count = g_range_tbl_ed80.count;
    int i;

    if (count == 0)
        return -9601;
    for (i = 0; i < count; i++) {
        if (g_range_tbl_ed80.entries[i].start <= addr
            && addr < g_range_tbl_ed80.entries[i].end) {
            PMC_Deallocate_Partition((void *)addr);
            return 0;
        }
    }
    return -9602;
}
