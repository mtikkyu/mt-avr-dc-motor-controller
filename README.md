# ATmega328P DC Motor Controller

Bare-metal (register-level) firmware for closed-loop speed control of a geared DC motor on an ATmega328P.
A cascaded PI controller, with a speed loop feeding a current loop, drives an H-bridge through 10 kHz PWM.
Speed and current are streamed over UART for live plotting.

> This project was developed as part of the course **010113027 Microprocessors & Embedded Computer Systems**,
> semester 2/2568 (academic year 2025), King Mongkut's University of Technology North Bangkok (KMUTNB).

## Features

- **Cascaded PI control**: an outer speed loop (10 ms) produces the current setpoint for an inner current loop (2 ms)
- **Fixed-point math only**: Q8 gains, no `float`
- **ADC synchronised to PWM**: Timer1 overflow auto-triggers every conversion; an EMA filter runs in the ISR
- **Quadrature encoder** on INT0 (1x decoding)
- **Custom drivers**: UART with RX ring buffer and `printf`, and `micros()` from Timer0
- **Open-loop duty mode** for testing the hardware and tuning gains

## Control architecture

```mermaid
flowchart TB
    SP(["Speed setpoint (RPM)"]) --> S1(("Σ"))
    S1 --> SPI["Speed PI<br/>every 10 ms"]
    SPI -->|"current setpoint<br/>±400 mA"| S2(("Σ"))
    S2 --> CPI["Current PI<br/>every 2 ms"]
    CPI -->|"duty ±1550<br/>+ DIR"| HB["H-bridge<br/>10 kHz PWM"]
    HB --> M["DC motor<br/>34:1 gearbox"]
    M --> ENC["Encoder<br/>Δcount / Δt"]
    M --> CS["Shunt + amp<br/>ADC + EMA"]
    ENC -->|"−"| S1
    CS -->|"−"| S2
```

The outer speed loop turns the speed error into a current setpoint, clamped to ±400 mA.
The inner current loop turns the current error into a signed PWM duty: the sign sets the DIR pin and the magnitude goes to OCR1A.
In open-loop mode (`d<duty>`), both PI blocks are bypassed and the duty goes straight to the H-bridge.

## Hardware

| Item | Value |
|---|---|
| MCU | ATmega328P @ 16 MHz |
| Motor | Geared DC motor, 34:1 gearbox |
| Encoder | 11 PPR on the motor shaft, channels A/B |
| Current sense | 0.05 Ω shunt + amplifier (gain 20), mid-supply offset (≈2.5 V at 0 A) |
| Motor driver | H-bridge with PWM / DIR / EN inputs |

### Pinout

| Pin | Arduino | Function |
|---|---|---|
| PB1 / OC1A | D9 | Motor PWM (10 kHz) |
| PB0 | D8 | Motor direction |
| PB2 | D10 | Motor driver enable (held high) |
| PD2 / INT0 | D2 | Encoder channel A |
| PD3 | D3 | Encoder channel B |
| PC0 / ADC0 | A0 | Current-sense amplifier output |
| PD0 / PD1 | D0 / D1 | UART RX / TX, 115200 8N1 |

## Build & flash

The project uses [PlatformIO](https://platformio.org/).

```bash
pio run                 # build
pio run -t upload       # flash
pio device monitor -b 115200
```

## Serial commands

End each command with Enter (`\n` or `\r`).

| Command | Effect |
|---|---|
| `300` | Speed mode (the default): set the output-shaft speed to 300 RPM. Negative values reverse the motor. |
| `0` | Stop: the PWM goes to 0 and the integrators reset |
| `d500` | Open-loop mode: PWM duty = 500 (range ±1550, where 1600 = 100 %) |

Telemetry is printed in [Teleplot](https://github.com/nesnes/teleplot) format: `>sp:` is the speed, `>t_sp:` the speed setpoint, `>i:` the current in mA and `>t_i:` the current setpoint.

## Tuning

Gains and limits are in [`include/main.h`](include/main.h).
Calibration constants are `K_CAL_SPEED` in `main.h` and `ADC_OFFSET` / `K_CAL_CURRENT` in [`include/adc.h`](include/adc.h).
If your motor, encoder or shunt differs, recompute these constants first:

```
K_CAL_SPEED   = 60,000,000 / (gear_ratio * PPR)            = 60e6 / (34 * 11)          ≈ 160428
K_CAL_CURRENT = (5000 mV / 1024) / (R_shunt * gain) * 256  = 4.883 / (0.05 * 20) * 256 ≈ 1250
ADC_OFFSET    = ADC reading at 0 A                          ≈ 511
```

PI gains are Q8 fixed point: `output = (Kp * error + Ki * sum_error) >> 8`.

## Project layout

```
include/   headers: pin macros, gains, calibration constants
src/
  main.cpp     control loops, serial commands
  timer.cpp    Timer1 PWM, Timer0 micros()
  adc.cpp      PWM-synchronised ADC + EMA filter
  encoder.cpp  quadrature encoder ISR
  uart.cpp     interrupt-driven UART
```

## Known limitations

- **Telemetry blocks the main loop.** The four `printf` lines send about 40 characters per pass, which takes about 3.5 ms at 115200 baud.
  As a result, the current loop actually runs about every 4 ms instead of every 2 ms, and the speed loop's period varies.
  The speed calculation uses the measured Δt, so the speed value stays correct, but the effective PI gains depend on this timing.
- **Coarse speed resolution.** With 1x decoding, the encoder gives 11 counts per motor revolution.
  One count in a 10 ms window is about 16 RPM at the output shaft, so low speeds are noisy.
  Switching to 4x decoding (INT0 + INT1, both edges) would improve this four times.
- **No setpoint shaping.** A step in the speed setpoint drives the speed loop straight into its ±400 mA limit, so expect overshoot on large steps.
- **Integrator clamping is the only anti-windup.**
- **No hardware over-current protection.** Current is limited only by the software setpoint clamp. A stalled motor or a firmware fault is not caught by hardware.
- **Fixed ADC offset.** `ADC_OFFSET` is a constant and is not calibrated at power-up, so amplifier drift appears as a current error.
- **Minimal command parsing.** Any text that is not a number is read as `0`, which stops the motor.

## License

[MIT](LICENSE)
