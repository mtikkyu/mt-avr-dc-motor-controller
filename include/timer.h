#ifndef INC_PWM_H_
#define INC_PWM_H_

#include "main.h"

#define TIM1_CHANNEL_1 (OCR1A)
#define MAXIMUM_DUTY   (int32_t)(1550)

#define SET_DUTY(x, y) (x = y)

extern void initPWM(void);
extern void initISRTimer0(void);

extern volatile uint32_t timer0_overflow_count;
extern uint32_t avr_micros();

#endif