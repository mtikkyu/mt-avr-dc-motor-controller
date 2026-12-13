#include "encoder.h"

volatile int32_t encoder_count = 0;

void initEncoder(void) {
    DDRD &= ~((1 << PD2) | (1 << PD3));
    PORTD |= (1 << PD2) | (1 << PD3);

    EICRA = (1 << ISC01) | (1 << ISC00);
    EIMSK |= (1 << INT0);
}

ISR(INT0_vect) {
    if (PIND & (1 << PD3)) {
        encoder_count++;
    } else {
        encoder_count--;
    }
}
