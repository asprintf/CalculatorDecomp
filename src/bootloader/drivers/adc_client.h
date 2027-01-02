#ifndef ADC_CLIENT_H
#define ADC_CLIENT_H

/* Client wrappers for the ADC driver (4). */

struct Driver;
extern struct Driver *g_adc_handle;

struct Driver *adc_get_handle(void);
int adc_cmd_set_period(unsigned int arg);
int adc_cmd_use_low_reference(unsigned int arg);
void adc_cmd_1005(void);
void adc_cmd_1004(void);
int adc_cmd_1003(unsigned int arg);
unsigned int adc_cmd_read_raw(unsigned int channel);

#endif /* ADC_CLIENT_H */
