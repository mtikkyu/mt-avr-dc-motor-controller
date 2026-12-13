#ifndef _MAIN_H_
#define _MAIN_H_

#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>
#include <util/atomic.h>

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "timer.h"

#define SET_BIT(x, y) (x |= (1 << y))
#define CLR_BIT(x, y) (x &= ~(1 << y))

#define GET_GPIO_INPUT(x, y) (x & (1 << y))

// RPM = dPulse * 60,000,000 us / (34 gear ratio * 11 PPR * dt us)
#define K_CAL_SPEED 160428L

#define KP_SPEED 1500
#define KI_SPEED 350
#define KD_SPEED 0

#define KP_CURRENT 300
#define KI_CURRENT 50

#define MAX_SUM_ERROR_SPEED (int32_t)(10000)
#define MAX_PID_SPEED       (int32_t)(400)

#define MAX_SUM_ERROR_CURRENT (int32_t)(6000)
#define MAX_PID_CURRENT       (MAXIMUM_DUTY)

#endif
