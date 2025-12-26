#ifndef __ADC_APP_H
#define __ADC_APP_H
#include "mydefine.h"

#include "stdint.h"

void adc_task(void);
void adc_dma_init(void);
void adc_tim_dma_init(void);
void save_adc_to_flash(void);
float get_latest_adc_voltage(void); //获取最新ADC电压值
uint32_t get_latest_adc_raw(void); //获取最新ADC原始值




#endif
