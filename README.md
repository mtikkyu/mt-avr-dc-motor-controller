# ATmega328P DC Motor Controller

Bare-metal (register-level) firmware for closed-loop speed control of a geared DC motor on an ATmega328P.
A cascaded PI controller, with a speed loop feeding a current loop, drives an H-bridge through 10 kHz PWM.
Speed and current are streamed over UART for live plotting.

[ภาษาไทยอยู่ด้านล่าง ↓](#ภาษาไทย)

## Features

- **Cascaded PI control**: an outer speed loop (10 ms) produces the current setpoint for an inner current loop (2 ms)
- **Fixed-point math only**: Q8 gains, no `float`
- **ADC synchronised to PWM**: Timer1 overflow auto-triggers every conversion; an EMA filter runs in the ISR
- **Quadrature encoder** on INT0 (1x decoding)
- **Custom drivers**: UART with RX ring buffer and `printf`, and `micros()` from Timer0
- **Open-loop duty mode** for testing the hardware and tuning gains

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

## License

[MIT](LICENSE)

---

## ภาษาไทย

Firmware แบบ bare-metal (เขียน register ตรง) สำหรับคุมความเร็ว DC motor แบบมีเกียร์ด้วย ATmega328P
ใช้ cascaded PI: speed loop ส่งค่าออกไปเป็น setpoint ของ current loop แล้วขับ H-bridge ผ่าน PWM 10 kHz
ส่งค่าความเร็วและกระแสออกทาง UART เพื่อ plot แบบ real-time ได้

### จุดเด่น

- **Cascaded PI**: speed loop ทุก 10 ms ส่ง setpoint ให้ current loop ที่ทำทุก 2 ms
- **ใช้แค่ fixed-point**: gain เป็น Q8 ไม่ใช้ `float` เลย
- **ADC sync กับ PWM**: Timer1 overflow สั่ง trigger ADC ทุกรอบ และกรองด้วย EMA ใน ISR
- **Encoder** ต่อที่ INT0 ใช้ 1x decoding
- **Driver เขียนเอง** ทั้ง UART (RX ring buffer + `printf`) และ `micros()` จาก Timer0
- **โหมด open-loop duty** ไว้ทดสอบ hardware และจูน gain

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

### License

[MIT](LICENSE) เอาไปใช้ แก้ไข หรือใช้เชิงพาณิชย์ได้ ขอแค่ให้คงข้อความ license ไว้
