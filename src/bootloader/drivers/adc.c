/* CFLAGS: -Os -fstack-protector */
/* ADC driver (4): measures all channels once in a while and keeps the averages. */

#include "adc.h"
#include "drv.h"
#include "libc.h"
#include "pmu_client.h"
#include "timer.h"
#include "tuning.h"
#include "uart.h"
#include "vic.h"

extern struct Driver g_drv_adc;
extern struct AdcPriv g_adc_priv;

#define ADC_IRQ         13
#define ADC_PERIPH      4
#define ADC_STACK_SIZE  2048
#define ADC_SAMPLES     10              /* the highest and the lowest one are dropped */

/* events */
#define ADC_EV_IDLE     2
#define ADC_EV_SAMPLE   16

/* full scale in mV */
#define ADC_RANGE_LOW   2443
#define ADC_RANGE       3225

void adc_set_low_reference(struct AdcPriv *adc, unsigned char on)
{
    adc->use_low_reference = on;
}

/* start one conversion of all channels. */
void adc_start_hisr(void)
{
    struct AdcHisr *hisr = TCC_Current_HISR_Pointer();
    struct AdcPriv *adc = hisr->drv->priv;
    unsigned int saved;
    unsigned int start;

    if (adc->use_low_reference == 1)
        ADC_REGS->low_reference = 1;
    else
        ADC_REGS->low_reference = 0;
    ADC_REGS->int_status |= 1;
    ADC_REGS->int_status |= 2;
    ADC_REGS->int_enable |= 1;
    ADC_REGS->int_enable |= 2;
    vic_enable_irq(ADC_IRQ);
    saved = TCT_Control_Interrupts((unsigned int)-1);
    ADC_REGS->ctrl = 0x70111;
    start = timer2_read_ticks_thunk();
    while ((unsigned short)(timer2_read_ticks_thunk() - start) <= 4)
        ;
    pmu_cmd_prepare_sleep();
    TCT_Control_Interrupts(saved);
}

void adc_lisr(void)
{
    vic_disable_irq(ADC_IRQ);
    TCT_Activate_HISR(&g_adc_priv.done_hisr);
}

void adc_stop(struct Driver *drv)
{
    (void)drv;
    vic_disable_irq(ADC_IRQ);
    ADC_REGS->int_status |= 1;
    ADC_REGS->int_status |= 2;
    ADC_REGS->ctrl = 0x71100;
    pmu_cmd_periph_off(ADC_PERIPH);
}

/* add a sample of every input; after the last one, make the averages and stop. */
void adc_add_sample(struct Driver *drv)
{
    struct AdcPriv *adc = drv->priv;
    unsigned int i, count;

    adc->samples++;
    for (i = 0; i < ADC_CHANNELS; i++) {
        unsigned int v = ADC_DATA(i);

        if (v > adc->inputs[i].max)
            adc->inputs[i].max = v;
        if (v < adc->inputs[i].min)
            adc->inputs[i].min = v;
        adc->inputs[i].sum += v;
    }
    if (adc->samples >= ADC_SAMPLES) {
        TCT_Protect(drv->lock);
        count = adc->samples - 2;
        for (i = 0; i < ADC_CHANNELS; i++) {
            adc->inputs[i].sum = adc->inputs[i].sum - adc->inputs[i].max - adc->inputs[i].min;
            adc->inputs[i].average = adc->inputs[i].sum / count;
        }
        TCT_Unprotect();
        adc->duration = timer2_read_ticks_thunk() - adc->start_ticks;
        adc->samples = 0;
        adc_stop(drv);
        TCT_Protect(drv->lock);
        adc->busy = 0;
        TCT_Unprotect();
        if (!adc->has_result) {
            SMC_Release_Semaphore(adc->ready_sem);
            adc->has_result = 1;
        }
        EVC_Set_Events(&adc->events, ADC_EV_IDLE, EV_OR);
    } else {
        TCT_Activate_HISR(&adc->start_hisr);
    }
}

/* a conversion is done. */
void adc_done_hisr(void)
{
    struct AdcHisr *hisr = TCC_Current_HISR_Pointer();
    unsigned int status = ADC_REGS->int_status;
    struct Driver *drv = hisr->drv;
    struct AdcPriv *adc = drv->priv;

    if (status & 1)
        ADC_REGS->int_status |= 1;
    if (status & 2) {
        ADC_REGS->int_status |= 2;
        TCT_Activate_HISR(&adc->start_hisr);
        return;
    }
    if (!adc->single)
        adc_add_sample(drv);
    else
        EVC_Set_Events(&adc->events, ADC_EV_SAMPLE, EV_OR);
}

/* start the timer again. The period is checked but not used: it stays at 100 ticks. */
int adc_set_period(struct AdcPriv *adc, unsigned int period)
{
    if (period <= 20)
        return -101;
    if (adc->timer.id == 0)
        return -26;
    TMS_Control_Timer(&adc->timer, TIMER_DISABLE);
    TMS_Delete_Timer(&adc->timer);
    return TMS_Create_Timer(&adc->timer, "ADC", adc_timer, 0, 100, 100, TIMER_ENABLE);
}

void adc_close(struct Driver *drv)
{
    struct AdcPriv *adc = drv->priv;
    void (*old)();
    unsigned int was_busy, got;

    drv->registered = 0;
    TCT_Protect(drv->lock);
    was_busy = adc->busy;
    adc->busy = 1;
    TCT_Unprotect();
    if (was_busy)
        EVC_Retrieve_Events(&adc->events, ADC_EV_IDLE, EV_OR_CONSUME, &got, 10);
    if (adc->timer.id) {
        TMS_Control_Timer(&adc->timer, TIMER_DISABLE);
        TMS_Delete_Timer(&adc->timer);
    }
    TCC_Register_LISR(vic_get_irq_bit(ADC_IRQ), 0, &old);
    if (adc->events.id)
        EVC_Delete_Event_Group(&adc->events);
    if (adc->ready_sem[3])
        SMC_Delete_Semaphore(adc->ready_sem);
    if (adc->done_hisr.id)
        TCC_Delete_HISR(&adc->done_hisr);
    if (adc->done_hisr.stack) {
        DMC_Deallocate_Memory(adc->done_hisr.stack);
        adc->done_hisr.stack = 0;
    }
    if (adc->start_hisr.id)
        TCC_Delete_HISR(&adc->start_hisr);
    if (adc->start_hisr.stack) {
        DMC_Deallocate_Memory(adc->start_hisr.stack);
        adc->start_hisr.stack = 0;
    }
    TCT_Protect(drv->lock);
    adc->busy = 0;
    TCT_Unprotect();
}

void adc_clock_on(struct Driver *drv)
{
    (void)drv;
    pmu_cmd_periph_on(ADC_PERIPH);
}

/* start measuring, unless it is already running. */
void adc_start(struct Driver *drv)
{
    struct AdcPriv *adc = drv->priv;
    unsigned int was_busy;
    int i;

    if (!drv->registered)
        return;
    TCT_Protect(drv->lock);
    was_busy = adc->busy;
    adc->busy = 1;
    TCT_Unprotect();
    if (was_busy)
        return;
    adc_clock_on(drv);
    adc->single = 0;
    for (i = 0; i < ADC_CHANNELS; i++) {
        adc->inputs[i].min = 0xFFFFFFFFu;
        adc->inputs[i].sum = 0;
        adc->inputs[i].max = 0;
    }
    adc->samples = 0;
    adc->start_ticks = timer2_read_ticks_thunk();
    TCT_Activate_HISR(&adc->start_hisr);
}

int adc_init(struct Driver *drv)
{
    struct AdcPriv *adc = drv->priv;
    void (*old)();
    void *stack = 0;
    unsigned int range;
    int status, i;

    adc->has_result = 0;
    range = adc->use_low_reference == 1 ? ADC_RANGE_LOW : ADC_RANGE;
    status = EVC_Create_Event_Group(&adc->events, "ADC_SPE");
    if (status != 0)
        goto fail;
    status = SMC_Create_Semaphore(adc->ready_sem, "ADC", 0, 6);
    if (status != 0)
        goto fail;
    status = DMC_Allocate_Memory(drv->pools[0], &stack, ADC_STACK_SIZE, 0);
    if (status != 0)
        goto fail;
    adc->done_hisr.stack = stack;
    status = TCC_Create_HISR(&adc->done_hisr, "ADCdone", adc_done_hisr, 1, stack, ADC_STACK_SIZE);
    if (status != 0)
        goto fail;
    adc->done_hisr.drv = drv;
    status = TCC_Register_LISR(vic_get_irq_bit(ADC_IRQ), adc_lisr, &old);
    if (status != 0)
        goto fail;
    status = DMC_Allocate_Memory(drv->pools[0], &stack, ADC_STACK_SIZE, 0);
    if (status != 0)
        goto fail;
    adc->start_hisr.stack = stack;
    status = TCC_Create_HISR(&adc->start_hisr, "ADCstart", adc_start_hisr, 1, stack, ADC_STACK_SIZE);
    if (status != 0)
        goto fail;
    adc->start_hisr.drv = drv;
    status = TMS_Create_Timer(&adc->timer, "ADC", adc_timer, 0, 100, 100, TIMER_ENABLE);
    if (status != 0)
        goto fail;
    vic_select_irq(ADC_IRQ);
    if (tuning_cmd_read(adc->calibration) != 0)
        memset(adc->calibration, 0xFF, sizeof(adc->calibration));
    for (i = 0; i < ADC_CHANNELS; i++) {
        if (adc->calibration[i].low == -1)
            adc->calibration[i].low = 3000;
        else
            adc->calibration[i].low = (range * (adc->calibration[i].low * adc->scale[i] / 1000) + 500) / 1000;
        if (adc->calibration[i].high == -1)
            adc->calibration[i].high = 4000;
        else
            adc->calibration[i].high = (range * (adc->calibration[i].high * adc->scale[i] / 1000) + 500) / 1000;
        if (drv->log)
            drv->log("../device/adc/src/ftadcc010.c", 564, 0x0A000040, 2, "ADC[%d] Calibration: Low = %d  High = %d\n\r",
                     i, adc->calibration[i].low, adc->calibration[i].high);
    }
    drv->registered = 1;
    ADC_REGS->ctrl &= ~1u;
    ADC_REGS->reg_11c = 2;
    ADC_REGS->reg_110 = 2400;
    ADC_REGS->reg_114 = 0x20201;
    ADC_REGS->reg_118 = 1;
    adc_start(drv);
    return status;
fail:
    adc_close(drv);
    return status;
}

void adc_timer(void)
{
    adc_start(&g_drv_adc);
}

/* average of a channel; waits for the first one. */
unsigned int adc_get_average(struct Driver *drv, unsigned int channel)
{
    struct AdcPriv *adc = drv->priv;
    unsigned int input, average;

    if (!adc->has_result && SMC_Obtain_Semaphore(adc->ready_sem, 100) == -50) {
        console_printf("ADC timeout!\r\n");
        pmu_cmd_prepare_sleep();
    }
    input = adc->input[channel];
    TCT_Protect(drv->lock);
    average = adc->inputs[input].average;
    TCT_Unprotect();
    return average;
}

/* voltage of a channel in mV, corrected with its calibration. */
int adc_get_mv(struct Driver *drv, unsigned int channel)
{
    struct AdcPriv *adc = drv->priv;
    unsigned int v = adc_get_average(drv, channel) * adc->scale[channel] / 1000;
    int mv;

    if (adc->use_low_reference == 1)
        mv = (int)(v * ADC_RANGE_LOW + 500) / 1000;
    else
        mv = (int)(v * ADC_RANGE + 500) / 1000;
    return (mv - adc->calibration[channel].low) * 1000 / (adc->calibration[channel].high - adc->calibration[channel].low) + 3000;
}

/* make a 32-bit random number from the lowest bits of the channels and the timer. */
unsigned int adc_make_random(struct Driver *drv)
{
    struct AdcPriv *adc = drv->priv;
    unsigned int got, was_busy, x;
    int bit, i;
    unsigned int bits;

    EVC_Retrieve_Events(&adc->events, ADC_EV_IDLE, EV_OR_CONSUME, &got, 0);
    TCT_Protect(drv->lock);
    was_busy = adc->busy;
    adc->busy = 1;
    TCT_Unprotect();
    if (was_busy) {
        EVC_Retrieve_Events(&adc->events, ADC_EV_IDLE, EV_OR_CONSUME, &got, 10);
        if (!drv->registered)
            return 0;
    }
    bits = 0;
    adc_clock_on(drv);
    adc->single = 1;
    for (bit = 0; bit < 32; bit++) {
        x = timer2_read_ticks_thunk();
        TCT_Activate_HISR(&adc->start_hisr);
        if (EVC_Retrieve_Events(&adc->events, ADC_EV_SAMPLE, EV_OR_CONSUME, &got, 10) == -50) {
            console_printf("ADC timeout!\r\n");
            pmu_cmd_prepare_sleep();
        }
        for (i = 0; i < 7; i++) {
            unsigned int v = ADC_DATA(adc->input[i]);

            if (v)
                x ^= v;
        }
        bits |= (x & 1) << bit;
    }
    adc_stop(drv);
    TCT_Protect(drv->lock);
    adc->busy = 0;
    TCT_Unprotect();
    EVC_Set_Events(&adc->events, ADC_EV_IDLE, EV_OR);
    return bits;
}

void adc_drv_ioctl(struct NuDriver *nu, struct DrvReq *req)
{
    struct Driver *drv = nu->info;
    struct AdcPriv *adc;

    if (!drv)
        return;
    adc = drv->priv;
    req->status = 0;
    switch ((int)req->cmd) {
    case 1:
        drv->pools[0] = (void *)req->len;
        drv->pools[1] = (void *)req->arg1;
        req->status = adc_init(drv);
        break;
    case 7:
        adc_close(drv);
        break;
    case 100:
        TMS_Control_Timer(&adc->timer, TIMER_DISABLE);
        break;
    case 101:
        adc_start(drv);
        TMS_Control_Timer(&adc->timer, TIMER_ENABLE);
        break;
    case 103:
        req->arg0 = adc->busy ? 2 : 0;
        break;
    case 1001:
        adc->has_result = 0;
        adc_start(drv);
        req->arg0 = adc_get_average(drv, req->arg0);
        break;
    case 1002:
        req->arg0 = adc_get_mv(drv, req->arg0);
        break;
    case 1003:
        break;
    case 1006:
        req->arg0 = adc_make_random(drv);
        break;
    case 1007:
        adc_set_low_reference(drv->priv, (unsigned char)req->arg0);
        break;
    case 1008:
        req->status = adc_set_period(drv->priv, req->arg0);
        break;
    default:
        req->status = -6;
        break;
    }
}
