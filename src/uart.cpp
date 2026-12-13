#include "uart.h"

static volatile uint8_t rx_buf[UART_BUFFER_SIZE];
static volatile uint8_t rx_buf_head = 0;
static volatile uint8_t rx_buf_tail = 0;

void UART_t::begin(uint32_t baud) {
  uint16_t ubrr_value = (F_CPU / (8UL * baud)) - 1;
  UBRR0H = (uint8_t)(ubrr_value >> 8);
  UBRR0L = (uint8_t)ubrr_value;
  UCSR0A = (1<<U2X0);
  UCSR0C = (1<<UCSZ01) | (1<<UCSZ00);
  UCSR0B = (1<<RXEN0) | (1<<TXEN0) | (1<<RXCIE0);
  sei();
}

void UART_t::write(char c) {
  while (!(UCSR0A & (1 << UDRE0)));
  UDR0 = c;
}

void UART_t::print(const char* s) {
  while (*s) { write(*s++); }
}

bool UART_t::available() {
  return (rx_buf_head != rx_buf_tail);
}

char UART_t::read() {
  if (rx_buf_head == rx_buf_tail) { return 0; }
  uint8_t data = rx_buf[rx_buf_tail];
  rx_buf_tail = (rx_buf_tail + 1) % UART_BUFFER_SIZE;
  return (char)data;
}

void UART_t::printf(const char* format, ...) {
    char buffer[64];

    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    print(buffer);
}

ISR(USART_RX_vect) {
  uint8_t data = UDR0;
  uint8_t next_head = (rx_buf_head + 1) % UART_BUFFER_SIZE;
  if (next_head != rx_buf_tail) {
    rx_buf[rx_buf_head] = data;
    rx_buf_head = next_head;
  }
}
