# ROBOSOCCER-Shaastra-2027-BOT1-2Joystick

Wireless 2v2 RoboSoccer drive system built for **IIT Madras Shaastra 2027** using a **Raspberry Pi Pico WH** receiver and an **ESP8266 NodeMCU** dual-joystick controller over a low-latency 40 Hz UDP link.

## Project Structure

* `2_Joystick_pico_wh/` — ESP8266 NodeMCU Arduino C++ dual-joystick transmitter firmware
* `main.py` — Raspberry Pi Pico WH MicroPython UDP receiver and PWM motor controller
* `README.md` — Hardware connections and setup guide

## Hardware Setup

* **Microcontrollers:** Raspberry Pi Pico WH (Robot AP) + ESP8266 NodeMCU ESP-12E (Controller)
* **Motor Drivers & Motors:** 2× BTS7960 43A H-Bridge drivers + 4× 12V 500 RPM DC gear motors
* **Controller Inputs:** 2× KY-023 analog joysticks (Left stick = Forward/Backward, Right stick = Left/Right)
* **Power:** 12V Sealed Lead-Acid (SLA) battery + LM2596 buck converter (`5.0V` to Pico `VSYS`)

## Wiring Pinout

### Controller (ESP8266 NodeMCU → 2× KY-023 Joysticks)
* **Left Stick `+5V`** → `D1` (GPIO 5)
* **Left Stick `GND`** → `D2` (GPIO 4)
* **Left Stick `VRy`** → `A0` (Forward / Reverse)
* **Right Stick `+5V`** → `D5` (GPIO 14)
* **Right Stick `GND`** → `D6` (GPIO 12)
* **Right Stick `VRx`** → `A0` (Left / Right steering — shared with `VRy`)

### Robot (Raspberry Pi Pico WH → Dual BTS7960 Drivers)
* **Left Motors (`BTS7960-A`):** `GP2` (`RPWM`), `GP3` (`LPWM`)
* **Right Motors (`BTS7960-B`):** `GP4` (`RPWM`), `GP5` (`LPWM`)
* **Power:** LM2596 `5V` → `VSYS`, Common `GND` → `GND`

## Quick Start

1. **Robot (`Pico WH`):** Upload `main.py` using Thonny and power on the 12V battery. Wait for the solid green onboard LED (`IITM_RoboBot_B` Wi-Fi AP active on `192.168.4.1:5005`).
2. **Controller (`ESP8266`):** Flash the `.ino` file inside `2_Joystick_pico_wh/` using Arduino IDE. Keep both joysticks untouched for `1.5s` on startup until the blue LED turns solid.

---

Built by **NN STUDIOS** | [YouTube @NNDIYSPIRIT](https://www.youtube.com/@NNDIYSPIRIT)
