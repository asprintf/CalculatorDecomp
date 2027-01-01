/* NAND/flash table and stats accessors. */

extern unsigned int g_nand_stats[];
extern unsigned int g_nand_map[];

/* return NAND stats array entry idx. */
unsigned int nand_stats_get(unsigned int idx)
{
    return g_nand_stats[idx];
}

/* return NAND map array entry idx. */
unsigned int nand_map_get(unsigned int idx)
{
    return g_nand_map[idx];
}

/* store val into NAND map array entry idx. */
void nand_map_set(unsigned int idx, unsigned int val)
{
    g_nand_map[idx] = val;
}

/* latch g_nand_stats[14] into g_nand_stats[13]. */
void nand_stats_latch(void)
{
    g_nand_stats[13] = g_nand_stats[14];
}
