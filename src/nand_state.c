/* NAND/flash table and stats accessors (0x000058D8..0x00005918). */

extern unsigned int g_nand_stats[];
extern unsigned int g_nand_map[];

unsigned int nand_stats_get(unsigned int idx)
{
    return g_nand_stats[idx];
}

unsigned int nand_map_get(unsigned int idx)
{
    return g_nand_map[idx];
}

void nand_map_set(unsigned int idx, unsigned int val)
{
    g_nand_map[idx] = val;
}

void nand_stats_latch(void)
{
    g_nand_stats[13] = g_nand_stats[14];
}
