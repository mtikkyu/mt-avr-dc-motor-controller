# ATmega328P DC Motor Controller

Bare-metal (register-level) firmware for closed-loop speed control of a geared DC motor on an ATmega328P.
A cascaded PI controller, with a speed loop feeding a current loop, drives an H-bridge through 10 kHz PWM.
Speed and current are streamed over UART for live plotting.

> This project was developed as part of the course **010113027 Microprocessors & Embedded Computer Systems**,
> semester 2/2568 (academic year 2025), King Mongkut's University of Technology North Bangkok (KMUTNB).

[ภาษาไทยอยู่ด้านล่าง ↓](#ภาษาไทย)

## Features

- **Cascaded PI control**: an outer speed loop (10 ms) produces the current setpoint for an inner current loop (2 ms)
- **Fixed-point math only**: Q8 gains, no `float`
- **ADC synchronised to PWM**: Timer1 overflow auto-triggers every conversion; an EMA filter runs in the ISR
- **Quadrature encoder** on INT0 (1x decoding)
- **Custom drivers**: UART with RX ring buffer and `printf`, and `micros()` from Timer0
- **Open-loop duty mode** for testing the hardware and tuning gains

## Control architecture

```mermaid
flowchart LR
    SP["Speed setpoint<br/>(RPM, from UART)"] --> S1(("Σ"))
    S1 -->|"speed error"| SPI["Speed PI<br/>every 10 ms"]
    SPI -->|"current setpoint<br/>(±400 mA)"| S2(("Σ"))
    S2 -->|"current error"| CPI["Current PI<br/>every 2 ms"]
    CPI -->|"duty ±1550<br/>+ direction"| HB["H-bridge<br/>10 kHz PWM"]
    HB --> M["DC motor<br/>34:1 gearbox"]
    M --> ENC["Encoder 11 PPR<br/>INT0, 1x"]
    ENC -->|"Δcount / Δt"| SPD["Speed calc"]
    SPD -->|"−"| S1
    M --> SH["Shunt 0.05 Ω<br/>+ amp ×20"]
    SH --> ADC["ADC, triggered by<br/>Timer1 overflow + EMA"]
    ADC -->|"−"| S2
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

---

## ภาษาไทย

Firmware แบบ bare-metal (เขียน register ตรง) สำหรับคุมความเร็ว DC motor แบบมีเกียร์ด้วย ATmega328P
ใช้ cascaded PI: speed loop ส่งค่าออกไปเป็น setpoint ของ current loop แล้วขับ H-bridge ผ่าน PWM 10 kHz
ส่งค่าความเร็วและกระแสออกทาง UART เพื่อ plot แบบ real-time ได้

> โปรเจกต์นี้เป็นส่วนหนึ่งของรายวิชา **010113027 Microprocessors & Embedded Computer Systems**
> ภาคเรียนที่ 2/2568 มหาวิทยาลัยเทคโนโลยีพระจอมเกล้าพระนครเหนือ (มจพ.)

### จุดเด่น

- **Cascaded PI**: speed loop ทุก 10 ms ส่ง setpoint ให้ current loop ที่ทำทุก 2 ms
- **ใช้แค่ fixed-point**: gain เป็น Q8 ไม่ใช้ `float` เลย
- **ADC sync กับ PWM**: Timer1 overflow สั่ง trigger ADC ทุกรอบ และกรองด้วย EMA ใน ISR
- **Encoder** ต่อที่ INT0 ใช้ 1x decoding
- **Driver เขียนเอง** ทั้ง UART (RX ring buffer + `printf`) และ `micros()` จาก Timer0
- **โหมด open-loop duty** ไว้ทดสอบ hardware และจูน gain

### โครงสร้างการควบคุม

ดู block diagram ในหัวข้อ [Control architecture](#control-architecture) ด้านบน
Speed loop แปลง error ของความเร็วเป็น current setpoint โดยจำกัดไว้ที่ ±400 mA
Current loop แปลง error ของกระแสเป็น duty แบบมีเครื่องหมาย เครื่องหมายใช้กำหนดขา DIR ส่วนขนาดส่งเข้า OCR1A
ในโหมด open-loop (`d<duty>`) จะข้าม PI ทั้งสองตัว แล้วส่ง duty ไปที่ H-bridge ตรงๆ

### Hardware และ Pinout

ดูตาราง [Hardware](#hardware) และ [Pinout](#pinout) ด้านบน
สรุปสั้นๆ: PWM อยู่ที่ D9, DIR ที่ D8, EN ที่ D10, encoder A/B ที่ D2/D3 และ current sense ที่ A0

### Build และ Flash

ใช้ PlatformIO: สั่ง `pio run` เพื่อ build, `pio run -t upload` เพื่อ flash และ `pio device monitor -b 115200` เพื่อเปิด serial

### คำสั่งทาง Serial

พิมพ์คำสั่งแล้วกด Enter

| คำสั่ง | ผล |
|---|---|
| `300` | โหมด speed (ค่าเริ่มต้น): ตั้งความเร็วแกนขาออกเป็น 300 RPM ใส่ค่าติดลบเพื่อหมุนกลับทาง |
| `0` | หยุด: PWM เป็น 0 และ reset integrator |
| `d500` | โหมด open-loop: ตั้ง PWM duty = 500 (ช่วง ±1550 โดย 1600 = 100 %) |

ค่าที่ส่งออกมาใช้ format ของ [Teleplot](https://github.com/nesnes/teleplot) จึงเปิด plot ใน VS Code ได้ทันที

### การจูน

Gain และ limit อยู่ใน `include/main.h`
ค่า calibration มี `K_CAL_SPEED` ใน `main.h` และ `ADC_OFFSET` / `K_CAL_CURRENT` ใน `include/adc.h`
ถ้าใช้ motor, encoder หรือ shunt ที่ต่างจากนี้ ให้คำนวณค่าพวกนี้ใหม่ก่อน ดูสูตรได้ในหัวข้อ [Tuning](#tuning) ด้านบน

### ข้อจำกัดที่รู้อยู่

- **Telemetry ทำให้ main loop ช้าลง:** `printf` 4 บรรทัดส่งประมาณ 40 ตัวอักษรต่อรอบ ที่ 115200 baud ใช้เวลาประมาณ 3.5 ms
  ผลคือ current loop ทำงานจริงประมาณทุก 4 ms แทนที่จะเป็น 2 ms และรอบของ speed loop ก็ไม่คงที่
  ค่าความเร็วยังถูกต้อง เพราะคำนวณจาก Δt ที่วัดจริง แต่ gain ที่ใช้ได้ผลจริงจะขึ้นกับจังหวะเวลานี้
- **ความละเอียดของความเร็วต่ำ:** encoder แบบ 1x ได้ 11 count ต่อรอบมอเตอร์
  ใน 10 ms นับได้ 1 count เท่ากับประมาณ 16 RPM ที่แกนขาออก ความเร็วต่ำจึงมี noise มาก
  ถ้าเปลี่ยนเป็น 4x (ใช้ INT0 + INT1 และนับทั้งสองขอบ) จะละเอียดขึ้น 4 เท่า
- **ไม่มีการปรับรูป setpoint:** ถ้าเปลี่ยน setpoint แบบ step ตัว speed loop จะชนเพดาน ±400 mA ทันที เมื่อ step ใหญ่จึงมี overshoot
- **Anti-windup มีแค่การ clamp integrator**
- **ไม่มี over-current protection ระดับ hardware:** กระแสถูกจำกัดแค่ด้วยการ clamp setpoint ใน software ถ้ามอเตอร์ติดขัดหรือ firmware มีปัญหา hardware จะไม่ตัดให้
- **ADC offset เป็นค่าคงที่:** `ADC_OFFSET` ไม่ได้ calibrate ตอนเปิดเครื่อง ถ้า amplifier drift ค่ากระแสจะเพี้ยนตาม
- **การ parse คำสั่งยังพื้นฐาน:** ข้อความที่ไม่ใช่ตัวเลขจะถูกอ่านเป็น `0` ซึ่งทำให้มอเตอร์หยุด

### License

[MIT](LICENSE) เอาไปใช้ แก้ไข หรือใช้เชิงพาณิชย์ได้ ขอแค่ให้คงข้อความ license ไว้
