#include "adc.h"

volatile uint16_t adc_raw = 0;
volatile int32_t adc_accumulator = 0;
volatile int16_t adc_filtered = 0;

void initADC(void) {
    DDRC &= ~(1 << DDC0);
    DIDR0 |= (1 << ADC0D);

    ADMUX = (1 << REFS0);
    ADCSRB = (1 << ADTS2) | (1 << ADTS1);
    ADCSRA = (1 << ADEN) | (1 << ADATE) | (1 << ADIE) |
             (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

    ADCSRA |= (1 << ADSC);
}

ISR(ADC_vect) {
    adc_raw = ADC;

    adc_accumulator = adc_accumulator + adc_raw - (adc_accumulator >> EMA_SHIFT);
    adc_filtered = adc_accumulator >> EMA_SHIFT;

    TIFR1 = (1 << TOV1);
}
