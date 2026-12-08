# Arduino Access Control System

An educational Arduino Uno access-control simulator built around a 4×4 keypad, a 16×2 parallel LCD, an active buzzer, and a tilt-switch tamper sensor.

## Video demonstration

[![Arduino Access Control Simulator demo preview](docs/gallery/demo-review.jpg)](docs/demo/demo.mp4)

[Watch the full 87-second demonstration (MP4)](docs/demo/demo.mp4).

## Prototype gallery

Photographs and frames from the physical Arduino demonstration.

| Hardware and wiring | Masked PIN entry |
| --- | --- |
| ![Arduino prototype wiring](docs/gallery/01-hardware-wiring.png) | ![Masked PIN on LCD](docs/gallery/02-pin-entry.png) |
| **HOT/COLD feedback** | **Security lockout** |
| ![HOT and COLD counts](docs/gallery/03-hot-cold-feedback.png) | ![System locked countdown](docs/gallery/04-security-lockout.png) |
| **Successful authentication** | **Tilt-switch sensor** |
| ![Access granted on LCD](docs/gallery/05-access-granted.png) | ![Physical tilt-switch demonstration](docs/gallery/06-tilt-switch.png) |

### Development setup

<img src="docs/gallery/development-setup.jpg" alt="Arduino connected to the development laptop" width="640">

[View the demonstration storyboard](docs/gallery/demo-review.jpg).

## Features

- Four-digit PIN entry through the matrix keypad; entered digits are masked on the LCD.
- Random PIN generation at startup.
- HOT/COLD feedback after an unsuccessful attempt:
  - **HOT**: correct digit in the correct position.
  - **COLD**: correct digit in the wrong position.
- Three failed attempts trigger a 30-second lockout.
- Active-buzzer patterns for successful access, failed attempts, and invalid input.
- Interrupt-based tilt/tamper detection; triggering the sensor disables normal operation and activates the alarm.
- Serial Monitor output at 9600 baud for demonstration and debugging.

## Hardware

- Arduino Uno
- 4×4 matrix keypad
- 16×2 LCD with parallel interface (no I²C backpack)
- Active buzzer module
- Tilt-switch module
- Breadboard and jumper wires

## Wiring

### 4×4 keypad

| Keypad connection | Arduino Uno |
|---|---|
| Row 1 | D11 |
| Row 2 | D10 |
| Row 3 | D9 |
| Row 4 | D8 |
| Column 1 | D7 |
| Column 2 | D6 |
| Column 3 | D5 |
| Column 4 | D4 |

### 16×2 LCD (parallel, 4-bit mode)

| LCD pin | Arduino Uno |
|---|---|
| RS | A0 |
| E | A1 |
| D4 | A2 |
| D5 | A3 |
| D6 | A4 |
| D7 | A5 |
| RW | GND |
| VSS | GND |
| VDD | 5V |

Connect the LCD contrast pin (V0) as required by your display module. The sketch uses the Arduino `LiquidCrystal` library in 4-bit mode.

### Other modules

| Module signal | Arduino Uno |
|---|---|
| Tilt-switch digital output | D2 |
| Active buzzer signal | D3 |
| Module power | 5V (where required) |
| Module ground | GND |

The tilt-switch input is configured with `INPUT_PULLUP` and triggers on a falling edge. Verify the signal polarity of your particular module.

## Software setup

Install the **Keypad** library through the Arduino IDE Library Manager. The **LiquidCrystal** library is normally included with the Arduino AVR board package.

1. Open `access_control.ino` in the Arduino IDE.
2. Select **Arduino Uno** and the correct serial port.
3. Compile and upload the sketch.
4. Open Serial Monitor at **9600 baud**.
5. Enter the four-digit PIN using the keypad and press `#` to submit. Press `*` to clear the current entry.

## Security notes and limitations

This is an educational prototype, not a production access-control system.

- The PIN is generated at startup. The sketch does not implement secure enrollment or PIN changing.
- Arduino's `random()` and the analog input used as a seed are not cryptographically secure.
- HOT/COLD feedback leaks information about the PIN and is included as a learning mechanic.
- Lockout and tamper state are stored in RAM and reset when the board restarts or loses power.
- The tilt switch detects movement/tilting; it is not a comprehensive physical-tamper sensor.
- The project simulates access control and rate-limiting after failed attempts; it does not perform an active brute-force attack.

Do not rely on this prototype to protect real property or sensitive assets.

## Repository contents

- `access_control.ino` — Arduino sketch.
- `README.md` — project overview, wiring, setup, and limitations.
- `docs/gallery/` — project photographs and demonstration frames.
- `docs/demo/` — demonstration video.

## License

No license is included. All rights are reserved by the copyright holder unless permission is granted separately.
