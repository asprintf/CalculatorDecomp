/* CFLAGS: -O2 -fno-schedule-insns */
/* Nucleus component data initialisers. */

#include "nucleus/nucleus.h"

/* initialize I/O driver manager list and protect state. */
void IOI_Initialize(void)
{
    IOD_List_Protect = 0;
    IOD_Created_Drivers_List = 0;
    IOD_Total_Drivers = 0;
}

/* initialize mailbox list and protect state. */
void MBI_Initialize(void)
{
    MBD_List_Protect = 0;
    g_nu_fd70 = 0;
    g_nu_fd74 = 0;
}

/* initialize pipe list and protect state. */
void PII_Initialize(void)
{
    PID_List_Protect = 0;
    g_nu_fd80 = 0;
    g_nu_fd8c = 0;
}

/* initialize partition memory pool list and protect state. */
void PMI_Initialize(void)
{
    PMD_List_Protect = 0;
    g_nu_fccc = 0;
    g_nu_fcc8 = 0;
}

/* initialize queue list and protect state. */
void QUI_Initialize(void)
{
    QUD_List_Protect = 0;
    g_nu_fd90 = 0;
    g_nu_fd94 = 0;
}

/* return pointer to Nucleus PLUS banner string. */
const char *RLC_Release_Information(void)
{
    return "Copyright MGC 2005 - Nucleus PLUS - v. 1.15";
}

/* initialize semaphore list and protect state. */
void SMI_Initialize(void)
{
    SMD_List_Protect = 0;
    SMD_Created_Semaphores_List = 0;
    SMD_Total_Semaphores = 0;
}

/* initialize task timer control node. */
void TMC_Init_Task_Timer(unsigned int *node, unsigned int arg)
{
    node[4] = 0;
    node[2] = arg;
    node[0] = 0;
    node[3] = 0;
}

/* initialize dynamic memory pool list and protect state. */
void DMI_Initialize(void)
{
    DMD_List_Protect = 0;
    DMD_Created_Pools_List = 0;
    DMD_Total_Pools = 0;
}

/* clear Nucleus system error code. */
void ERI_Initialize(void)
{
    ERD_Error_Code = 0;
}

/* initialize event flag group list and protect state. */
void EVI_Initialize(void)
{
    EVD_List_Protect = 0;
    g_nu_fdac = 0;
    g_nu_fda0 = 0;
}

/* initialize history logging state and protect control. */
void HII_Initialize(void)
{
    HID_History_Protect = 0;
    g_nu_fdb4 = 0;
    g_nu_fdb8 = 0;
    g_nu_fdc4 = 0;
    g_nu_fdb0 = 0;
}
