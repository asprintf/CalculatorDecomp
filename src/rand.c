/* Minimal LCG PRNG (0x00015350..0x000153FC). */

extern unsigned int g_rand_seed;

int rand(void)
{
    g_rand_seed = g_rand_seed * 11035U + 12345U;
    return (int)((g_rand_seed / 32767U) & 0x7FFFU);
}

void srand(unsigned int seed)
{
    g_rand_seed = seed;
}

/* 0x00015398: reentrant rand() that keeps its state in *seed. */
int rand_r(unsigned int *seed)
{
    unsigned int s = *seed;

    s = s ? s : 1U;
    s = s * 11035U + 12345U;
    *seed = s;
    return (int)((s / 32767U) & 0x7FFFU);
}
