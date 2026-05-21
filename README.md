# ELM327 V1.5 Car Dashboard Upgrade

> Arduino + ELM327 + OLED project  
> Upgrade your ELM327 OBD-II adapter to display live car data on an OLED screen.

## Features

- Read coolant temperature
- Read battery voltage
- Read fuel level (in % and liters)
- Supports Ford Focus 2 (CAN 11bit 500k)
- Simple OLED display output
- Modular code for future expansion

## Hardware

- Arduino (Uno, Nano, etc.)
- ELM327 V1.5 OBD-II interface
- OLED display (I2C recommended)
- Jumper wires

## Wiring

- ELM RX → Arduino TX (pin 4)
- ELM TX → Arduino RX (pin 3)
- OLED SCL → Arduino A5
- OLED SDA → Arduino A4
- Power: 5V/GND

## Code Structure

- `ELM327.ino` — main Arduino sketch
- `ELMInterface.h` / `.cpp` — optional, encapsulate ELM commands
- `OLEDDisplay.h` / `.cpp` — optional, display handling

## Usage

1. Upload sketch to Arduino
2. Open Serial Monitor at 115200
3. Wait for `ELM READY` message
4. See live data on Serial or OLED

## Screenshots

![OLED Example](assets/oled_example.png)

## License

MIT