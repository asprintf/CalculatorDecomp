/* Nucleus PLUS v1.15 data initializers, stubs, and small helpers (0x00016D2C..0x0001C74C). */

extern unsigned int g_nu_fcb8, g_nu_fcc0, g_nu_fcc4;
extern unsigned int g_nu_fd70, g_nu_fd74, g_nu_fd78;
extern unsigned int g_nu_fd80, g_nu_fd84, g_nu_fd8c;
extern unsigned int g_nu_fcc8, g_nu_fccc, g_nu_fcd0;
extern unsigned int g_nu_fd90, g_nu_fd94, g_nu_fd98;
extern unsigned int g_nu_f710, g_nu_f714, g_nu_f71c;
extern unsigned int g_nu_f720, g_nu_f724, g_nu_f728;
extern unsigned int g_nu_f70c;
extern unsigned int g_nu_fda0, g_nu_fda4, g_nu_fdac;
extern unsigned int g_nu_fdb0, g_nu_fdb4, g_nu_fdb8, g_nu_fdbc, g_nu_fdc4;
extern unsigned int g_ncs_fe44;

void nu_init_16d2c(void)
{
    g_nu_fcb8 = 0;
    g_nu_fcc4 = 0;
    g_nu_fcc0 = 0;
}

void nu_init_16d58(void)
{
    g_nu_fd78 = 0;
    g_nu_fd70 = 0;
    g_nu_fd74 = 0;
}

void nu_init_16d84(void)
{
    g_nu_fd84 = 0;
    g_nu_fd80 = 0;
    g_nu_fd8c = 0;
}

void nu_init_17198(void)
{
    g_nu_fcd0 = 0;
    g_nu_fccc = 0;
    g_nu_fcc8 = 0;
}

void nu_init_171c4(void)
{
    g_nu_fd98 = 0;
    g_nu_fd90 = 0;
    g_nu_fd94 = 0;
}

void nu_init_171fc(void)
{
    g_nu_f714 = 0;
    g_nu_f710 = 0;
    g_nu_f71c = 0;
}

void nu_list_node_init(unsigned int *node, unsigned int arg)
{
    node[4] = 0;
    node[2] = arg;
    node[0] = 0;
    node[3] = 0;
}

void nu_init_179e0(void)
{
    g_nu_f728 = 0;
    g_nu_f724 = 0;
    g_nu_f720 = 0;
}

void nu_init_17a0c(void)
{
    g_nu_f70c = 0;
}

void nu_init_17a20(void)
{
    g_nu_fda4 = 0;
    g_nu_fdac = 0;
    g_nu_fda0 = 0;
}

void nu_init_17a4c(void)
{
    g_nu_fdbc = 0;
    g_nu_fdb4 = 0;
    g_nu_fdb8 = 0;
    g_nu_fdc4 = 0;
    g_nu_fdb0 = 0;
}

int nu_stub_zero_18368(void) { return 0; }
int nu_stub_zero_18370(void) { return 0; }
int nu_stub_zero_18378(void) { return 0; }
int nu_stub_zero_18380(void) { return 0; }
int nu_stub_zero_183cc(void) { return 0; }
int nu_stub_zero_183d4(void) { return 0; }
int nu_stub_zero_183dc(void) { return 0; }
int nu_stub_zero_183ec(void) { return 0; }
int nu_stub_zero_183f4(void) { return 0; }
int nu_stub_zero_183fc(void) { return 0; }
int nu_stub_zero_18404(void) { return 0; }

void ncs_set_5th_arg(int a, int b, int c, int d, unsigned int val)
{
    (void)a;
    (void)b;
    (void)c;
    (void)d;
    g_ncs_fe44 = val;
}

struct NcsStream {
    unsigned int val;        /* +0x000 */
    unsigned int pad[161];   /* +0x004..0x287 */
    int count;               /* +0x288 */
    unsigned int hist[12];   /* +0x28C..0x2BB */
};

void ncs_stream_push(struct NcsStream *s)
{
    if (s->count <= 11)
        s->hist[s->count] = s->val;
    s->count++;
}
