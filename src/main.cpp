#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "main.h"
#include "timer.h"
#include "uart.h"
#include "encoder.h"
#include "adc.h"

enum ControlMode : uint8_t { MODE_SPEED = 0, MODE_DUTY = 1 };

UART_t Serial;

volatile int32_t motor_current = 0;

static ControlMode control_mode = MODE_SPEED;

static char input_buffer[16];
static uint8_t input_index = 0;

static int32_t setpoint_speed = 0;
static int32_t setpoint_current = 0;
static int16_t input_duty = 0;

static int32_t previous_pulse = 0;
static int32_t motor_speed = 0;

static int32_t sum_error_speed = 0;
static int32_t sum_error_current = 0;

static uint32_t time_speed_loop = 0;
static uint32_t time_current_loop = 0;
static uint32_t pre_time_speed = 0;

static int32_t sp_accumulator = 0;

static int32_t clamp(int32_t x, int32_t limit) {
  if (x > limit) return limit;
  if (x < -limit) return -limit;
  return x;
}

static void apply_duty(int32_t duty) {
  if (duty >= 0) CLR_BIT(PORTB, PB0);
  else           SET_BIT(PORTB, PB0);
  SET_DUTY(TIM1_CHANNEL_1, (uint16_t)(duty >= 0 ? duty : -duty));
}

static void reset_controllers(void) {
  sum_error_speed = 0;
  sum_error_current = 0;
  setpoint_current = 0;
}

static void handle_command(const char* cmd) {
  if (cmd[0] == 'd' || cmd[0] == 'D') {
    input_duty = (int16_t)clamp(atoi(cmd + 1), MAXIMUM_DUTY);
    if (control_mode != MODE_DUTY) {
      control_mode = MODE_DUTY;
      reset_controllers();
    }
    Serial.printf("mode=duty duty=%d\n", input_duty);
  } else {
    setpoint_speed = atol(cmd);
    if (control_mode != MODE_SPEED) {
      control_mode = MODE_SPEED;
      reset_controllers();
    }
    Serial.printf("mode=speed sp=%ld\n", (long)setpoint_speed);
  }
}

static void poll_serial(void) {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\r' || c == '\n') {
      if (input_index > 0) {
        input_buffer[input_index] = '\0';
        handle_command(input_buffer);
        input_index = 0;
      }
    } else if (input_index < sizeof(input_buffer) - 1) {
      input_buffer[input_index++] = c;
    }
  }
}

static void speed_loop(void) {
  int32_t count;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    count = encoder_count;
  }

  int32_t delta_pulse = count - previous_pulse;
  previous_pulse = count;

  uint32_t now = avr_micros();
  uint32_t delta_time = now - pre_time_speed;
  pre_time_speed = now;

  motor_speed = (delta_pulse * K_CAL_SPEED) / (int32_t)delta_time;

  if (control_mode != MODE_SPEED) return;

  sp_accumulator = sp_accumulator + setpoint_speed - (sp_accumulator >> 3);
  int32_t sp_filtered = sp_accumulator >> 3;
  int32_t error = sp_filtered - motor_speed;

  sum_error_speed = clamp(sum_error_speed + error, MAX_SUM_ERROR_SPEED);

  int32_t pi = (KP_SPEED * error + KI_SPEED * sum_error_speed) >> 8;
  pi = clamp(pi, MAX_PID_SPEED);

  setpoint_current = (setpoint_speed == 0) ? 0 : pi;
}

static void current_loop(void) {
  int16_t adc;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    adc = adc_filtered;
  }
  motor_current = -(((int32_t)(adc - ADC_OFFSET) * K_CAL_CURRENT) >> 8);

  if (control_mode == MODE_DUTY) {
    apply_duty(input_duty);
    return;
  }

  int32_t error = setpoint_current - motor_current;
  sum_error_current = clamp(sum_error_current + error, MAX_SUM_ERROR_CURRENT);

  int32_t pi = (KP_CURRENT * error + KI_CURRENT * sum_error_current) >> 8;
  pi = clamp(pi, MAX_PID_CURRENT);

  if (setpoint_speed == 0) {
    reset_controllers();
    pi = 0;
  }
  apply_duty(pi);
}

int main(void) {
  _delay_ms(300);
  Serial.begin(115200);

  SET_BIT(DDRB, PB5);
  CLR_BIT(PORTB, PB5);

  SET_BIT(DDRB, PB2);
  SET_BIT(PORTB, PB2);

  SET_BIT(DDRB, PB0);
  CLR_BIT(PORTB, PB0);

  initPWM();
  initEncoder();
  initADC();

  initISRTimer0();

  for (;;) {
    poll_serial();

    if (avr_micros() - time_speed_loop > 10000) {
      time_speed_loop = avr_micros();
      speed_loop();
    }

    if (avr_micros() - time_current_loop > 2000) {
      time_current_loop = avr_micros();
      current_loop();
    }

    Serial.printf(">t_sp: %ld\n", (long)setpoint_speed);
    Serial.printf(">t_i: %ld\n", (long)setpoint_current);
    Serial.printf(">sp: %ld\n", (long)motor_speed);
    Serial.printf(">i: %ld\n", (long)motor_current);
  }
  return 0;
}
