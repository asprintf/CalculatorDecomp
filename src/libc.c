/* Minimal C string/memory helpers (0x00015498..0x000156F8). */

void *memset(void *dst, int val, unsigned int n)
{
    unsigned char *p = (unsigned char *)dst;
    unsigned char c = (unsigned char)val;
    unsigned int i;

    if (n >= 32U) {
        unsigned int w = ((unsigned int)c << 24) |
                         ((unsigned int)c << 16) |
                         ((unsigned int)c << 8) |
                         (unsigned int)c;
        while ((unsigned int)p & 3U) {
            *p++ = c;
            n--;
        }
        for (i = 0; i < (n & ~3U); i += 4U)
            *(unsigned int *)(p + i) = w;
        p += (n & ~3U);
        n &= 3U;
        for (i = 0; i != n; i++)
            p[i] = c;
    } else {
        for (i = 0; i != n; i++)
            p[i] = c;
    }
    return dst;
}

unsigned int strlen(const char *s)
{
    unsigned int n = 0;

    while (*s++)
        n++;
    return n;
}

char *strncpy(char *dst, const char *src, unsigned int n)
{
    char *d = dst;
    unsigned int i;

    while (n != 0) {
        n--;
        if ((*d = *src) == '\0')
            break;
        d++;
        src++;
    }
    for (i = 0; i != n; i++)
        d[i] = '\0';
    return dst;
}
