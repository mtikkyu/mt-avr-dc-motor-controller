#ifndef INC_ADC_H_
#define INC_ADC_H_

#include "main.h"

#define ADC_OFFSET 511
#define K_CAL_CURRENT 1250
#define EMA_SHIFT 6

extern volatile uint16_t adc_raw;
extern void initADC(void);

extern volatile int16_t adc_filtered;
extern volatile int32_t adc_accumulator;
extern volatile int32_t motor_current;

#endif
