#include "timer.h"

volatile uint32_t timer0_overflow_count = 0;

uint32_t avr_micros(void) {
    uint32_t current_overflows;
    uint8_t current_ticks;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        current_overflows = timer0_overflow_count;
        current_ticks = TCNT0;

        if ((TIFR0 & (1 << TOV0)) && (current_ticks < 255)) {
            current_overflows++;
        }
    }

    return ((current_overflows << 8) + current_ticks) * 4;
}

void initPWM(void) {
  SET_BIT(DDRB, PB1);

  TCCR1A = (1 << COM1A1) | (1 << WGM11);
  TCCR1B = (1 << WGM13) | (1 << WGM12) | (1 << CS10);
  ICR1 = 1600;

  OCR1A = 0;
}

void initISRTimer0(void) {
    TCCR0A = 0;
    TCCR0B = (1 << CS01) | (1 << CS00);
    TIMSK0 |= (1 << TOIE0);
}

ISR(TIMER0_OVF_vect) {
    timer0_overflow_count++;
}
