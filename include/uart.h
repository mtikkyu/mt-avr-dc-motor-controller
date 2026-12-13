#ifndef INC_UART_H_
#define INC_UART_H_

#include "main.h"
#include <stdarg.h>

#define UART_BUFFER_SIZE 64

class UART_t {
  public:
    UART_t(){}
    void begin(uint32_t baud);
    void write(char c);
    void print(const char* s);
    char read();
    bool available();

    void printf(const char* format, ...);
};

extern UART_t Serial;

#endif