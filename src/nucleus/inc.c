/* CFLAGS: -O2 */
/* Clean-room Nucleus PLUS v1.15 inc.c reconstructed from disassembly. */

#include "nu_internal.h"

/* 0x0001EEF0: zero-initialize Nucleus task/HISR/LISR scheduler globals. */
void TCI_Initialize(void)
{
    int i;

    g_nu_f790 = 0u;
    g_nu_fc60 = 0u;
    for (i = 0; i < 256; i++)
        g_nu_f794[i] = 0u;
    g_nu_fc5c = 0u;
    for (i = 0; i < 32; i++)
        g_nu_f74c[i] = 0u;
    g_nu_fc4c = 256;
    g_nu_fc50 = 0u;
    g_nu_f748 = 0u;
    TCD_Current_Thread = 0u;
    TCD_Created_HISRs_List = 0u;
    TCD_Total_HISRs = 0u;
    for (i = 0; i < 3; i++) {
        g_nu_f730[i] = 0u;
        g_nu_f73c[i] = 0u;
    }
    for (i = 0; i < 33; i++)
        g_nu_fc20[i] = 0u;
    for (i = 0; i < 33; i++)
        g_nu_fb9c[i] = 0u;
    g_nu_fc64 = 0u;
    g_nu_f76c = 0u;
    g_nu_f770 = 0u;
    TCD_System_Protect = 0u;
    g_nu_fc54 = 0u;
    TCD_HISR_Protect = 0u;
    g_nu_fc48 = 0u;
}

/* 0x00016A3C: run Nucleus subsystem initialization sequence and enter scheduler. */
void INC_Initialize(unsigned int arg)
{
    g_nu_fcb4 = 1u;
    RLC_Release_Information();
    ERI_Initialize();
    HII_Initialize();
    TCI_Initialize();
    MBI_Initialize();
    QUI_Initialize();
    PII_Initialize();
    SMI_Initialize();
    EVI_Initialize();
    PMI_Initialize();
    DMI_Initialize();
    TMI_Initialize();
    IOI_Initialize();
    Application_Initialize(arg);
    g_nu_fcb4 = 2u;
    TCT_Schedule();
}

