# AirWise Wiring Guide

Board: **Arduino MKR WiFi 1010**. Pin names below are the ones printed on the board.

![AirWise with the lid open and each part labelled](media/wiring/airwise-wiring-photo.jpg)

## Power

| Arduino pin | Powers |
|---|---|
| **VCC** (3.3 V) | SCD30, OLED, DHT22 |
| **5V** | PM2.5 sensor, NeoPixel |
| **GND** | Every part (common ground) |

Leave the Arduino's **VIN** pin empty. Never connect 5 V to the 3.3 V rail or to a signal pin.

## Connections

| Part | Part pin | Connect to |
|---|---|---|
| **SCD30** (CO₂) | VIN | 3.3 V |
| | GND | GND |
| | SDA | D11 |
| | SCL | D12 |
| **OLED display** | VCC | 3.3 V |
| | GND | GND |
| | SDA | D11 (shared with SCD30) |
| | SCL | D12 (shared with SCD30) |
| **DHT22** (temperature, humidity) | 1 – VCC | 3.3 V |
| | 2 – DATA | D2 |
| | 3 | Not connected |
| | 4 – GND | GND |
| **Plantower PM2.5 sensor** (through its breakout board) | 5V | 5V |
| | GND | GND |
| | Data output | D13 (RX) |
| **Rotary encoder** | A | D3 |
| | B | D4 |
| | Common | GND |
| | Push switch | Not connected |
| **NeoPixel Stick** (8 LEDs) | DIN | D5 |
| | 5VDC | 5V |
| | GND | GND |
| **LiPo battery** (3.7 V) | 2-pin plug | Battery socket on the Arduino |

**DHT22 notes**

- Pins are numbered 1 to 4 from left to right, with the white grille facing you and the pins pointing down.
- Add a 10 kΩ resistor between pin 2 (DATA) and 3.3 V.

## Before powering on

1. Unplug USB and the battery before changing any wire.
2. Use a multimeter to check that 3.3 V, 5 V and GND are not shorted together.
3. Check the battery plug polarity.
4. Test with USB power first. On battery alone, the 5V pin may not supply the PM2.5 sensor and NeoPixel.

## Quick check

| Problem | Check |
|---|---|
| OLED blank and no CO₂ reading | D11, D12 and GND |
| No temperature or humidity | DHT22 pin order and the 10 kΩ resistor |
| No PM2.5 reading | 5V supply and the D13 wire |
| Knob does not change the mode | D3, D4 and the common pin to GND |
| LEDs stay off | D5 goes to **DIN**, not DOUT |
