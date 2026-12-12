# Mini Arduino Drone

A small drone built with an Arduino Nano, 4 brushed motors, an MPU6050 and an NRF24L01 radio. Includes a custom controller with 2 joysticks and an OLED display.

![Arduino](https://img.shields.io/badge/Arduino-Nano-00979D?logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-Arduino-00599C?logo=cplusplus&logoColor=white)
![KiCad](https://img.shields.io/badge/KiCad-PCB-314CB0?logo=kicad&logoColor=white)
![NRF24L01](https://img.shields.io/badge/Radio-NRF24L01-1f6feb)
![MPU6050](https://img.shields.io/badge/IMU-MPU6050-orange)
![3D Printed](https://img.shields.io/badge/Frame-3D%20Printed-success)
![Status](https://img.shields.io/badge/status-work%20in%20progress-yellow)

<img src="docs/images/drone.jpg" alt="Drone" width="600">

---

## Parts

### Drone

| Part                             |  Qty  |
| -------------------------------- | :---: |
| Arduino Nano                     |   1   |
| Coreless DC motor 7×17 mm, 3.7 V |   4   |
| DRV8833 motor driver module      |   2   |
| NRF24L01 radio module            |   1   |
| MPU6050 (GY-521)                 |   1   |
| 5 V fixed boost converter        |   1   |
| 1S LiPo battery, 3.7 V           |   1   |
| 3D-printed frame and propellers  | 1 set |

### Controller

| Part                      | Qty |
| ------------------------- | :-: |
| Arduino Nano              |  1  |
| Analog joystick           |  2  |
| SSD1306 OLED 128×64 (I2C) |  1  |
| NRF24L01 radio module     |  1  |
| 18650 cells               |  2  |

---

## Pinout (drone)

| Nano pin        | Connects to                |
| --------------- | -------------------------- |
| D6              | DRV1 AIN1 (motor 1, PWM)   |
| D3              | DRV1 BIN1 (motor 2, PWM)   |
| D5              | DRV2 AIN1 (motor 3, PWM)   |
| D9              | DRV2 BIN1 (motor 4, PWM)   |
| D7 / D8         | NRF CE / CSN               |
| D11 / D12 / D13 | NRF MOSI / MISO / SCK      |
| A4 / A5         | MPU6050 SDA / SCL          |
| 5V              | Boost output + MPU6050 VCC |
| 3V3             | NRF VCC                    |
| GND             | Common GND                 |
| VIN             | Not connected              |

---
