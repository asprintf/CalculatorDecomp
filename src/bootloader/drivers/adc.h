#ifndef ADC_H
#define ADC_H

/* ADC driver (4) for the Faraday FTADCC010. */

#include "events.h"

struct DrvReq;
struct Driver;

#define ADC_CHANNELS  8

struct AdcRegs {
    unsigned int data[ADC_CHANNELS];     /* +0x000 */
    unsigned int pad_020[56];
    unsigned int ctrl;                   /* +0x100 */
    unsigned int low_reference;          /* +0x104 */
    unsigned int int_enable;             /* +0x108 */
    unsigned int int_status;             /* +0x10C: bit 0 channel done, bit 1 overrun; write 1 to clear */
    unsigned int reg_110;
    unsigned int reg_114;
    unsigned int reg_118;
    unsigned int reg_11c;
};

#define ADC_BASE  0x900B0000u
#define ADC_REGS  ((volatile struct AdcRegs *)ADC_BASE)
#define ADC_DATA(input)  (*(volatile unsigned int *)(ADC_BASE + ((input) & 7) * 4))

/* High-level interrupt handler with its driver. */
struct AdcHisr {
    struct NuNode created;               /* +0x00: struct NuHisr */
    unsigned int id;                     /* +0x0C */
    unsigned int pad_10[17];
    struct Driver *drv;                  /* +0x54 */
    void *stack;                         /* +0x58 */
};

struct AdcCalibration {
    int low;                             /* mV measured for 3000 mV */
    int high;                            /* mV measured for 4000 mV */
};

struct AdcChannel {
    unsigned int average;
    unsigned int sum;
    unsigned int max;
    unsigned int min;
};

struct AdcPriv {
    unsigned char single;                /* +0x000: 1 = take one sample at a time, for random numbers */
    unsigned int busy;                   /* +0x004 */
    unsigned char use_low_reference;     /* +0x008 */
    unsigned int scale[ADC_CHANNELS];    /* +0x00C: of the voltage dividers, in 1/1000 */
    unsigned int input[ADC_CHANNELS];    /* +0x02C: ADC input of each channel */
    struct AdcCalibration calibration[ADC_CHANNELS];     /* +0x04C: from the tuning data */
    struct AdcChannel inputs[ADC_CHANNELS];              /* +0x08C */
    unsigned int samples;                /* +0x10C */
    unsigned short start_ticks;          /* +0x110 */
    unsigned short duration;             /* +0x112 */
    struct NuAppTimer timer;             /* +0x114 */
    struct NuEventGroup events;          /* +0x158 */
    unsigned int ready_sem[10];          /* +0x17C */
    struct AdcHisr start_hisr;           /* +0x1A4 */
    struct AdcHisr done_hisr;            /* +0x200 */
    unsigned int has_result;             /* +0x25C */
};

void adc_set_low_reference(struct AdcPriv *adc, unsigned char on);
void adc_start_hisr(void);
void adc_lisr(void);
void adc_stop(struct Driver *drv);
void adc_add_sample(struct Driver *drv);
void adc_done_hisr(void);
int adc_set_period(struct AdcPriv *adc, unsigned int period);
void adc_close(struct Driver *drv);
void adc_clock_on(struct Driver *drv);
void adc_start(struct Driver *drv);
int adc_init(struct Driver *drv);
void adc_timer(void);
unsigned int adc_get_average(struct Driver *drv, unsigned int channel);
int adc_get_mv(struct Driver *drv, unsigned int channel);
unsigned int adc_make_random(struct Driver *drv);
void adc_drv_ioctl(struct NuDriver *nu, struct DrvReq *req);

#endif /* ADC_H */
