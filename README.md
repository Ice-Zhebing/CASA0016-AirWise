# AirWise

**A smart ventilation advisor for study and sleep**  
Zhebing Xia · CASA0016 · UCL

I study and sleep in the same room. When it feels stuffy, I often wonder whether opening the window will help or just let in cold air. I built AirWise to help me decide.

[19-second demo](acf9d9688d957319ba1209759f0cfc8d_raw.mp4) · [Arduino sketch](ventilation_api.ino) · [Annotated hardware photo](Hardware.png)

## How it works

Turn the knob to switch between Study and Sleep. A green light means open the window and a red light means keep it closed. The OLED explains why and tells you when to open it only briefly.

In the video, the room stays at 21.9°C and CO₂ is around 970 ppm. The light turns green when I switch from Sleep to Study because I set the CO₂ threshold to 900 ppm for studying and 1,000 ppm for sleeping.

I also set a wider temperature range for Sleep (16–25°C) than for Study (20–24°C). AirWise compares indoor and outdoor conditions to see whether opening the window would help with temperature, humidity or fine particles. If essential readings are missing, the light stays red.

Indoor readings refresh about every 2.5 seconds. Every 10 minutes, the Arduino requests [weather](https://open-meteo.com/en/docs) and [air quality](https://open-meteo.com/en/docs/air-quality-api) from Open-Meteo. These estimates may differ from conditions at the window.

## Hardware and wiring

- The SCD30 CO₂ sensor and SSD1306 OLED share the I²C bus on D11 (SDA) and D12 (SCL).
- The Plantower PM2.5 sensor sends readings to D13 (Serial1 RX) at 9,600 baud.
- The DHT22 measures temperature and humidity on D2, with a 10 kΩ pull-up resistor to 3.3 V.
- The rotary encoder connects to D3, D4 and GND. D5 connects to DIN on the eight-LED NeoPixel Stick.

Use USB power and a common ground. The SCD30, DHT22 and OLED use 3.3 V. The particulate sensor needs 5 V. Battery-only operation remains unverified.

## Setup

1. Install **Arduino SAMD Boards** in Arduino IDE and select **Arduino MKR WiFi 1010**.
2. Install WiFiNINA, Adafruit SCD30, Adafruit SSD1306, Adafruit GFX Library, DHT sensor library by Adafruit and Adafruit NeoPixel with their dependencies.
3. Create a local `ventilation_api` folder outside Git. Copy `ventilation_api.ino` and [arduino_secrets_example.h](arduino_secrets_example.h) into it. Rename the header to `arduino_secrets.h` and set `WIFI_NAME` and `WIFI_PASSWORD`.
4. For another location, change both coordinate pairs in `updateOutdoor()`. Upload via USB and check Serial Monitor at **115200 baud**.

<details>
<summary>Design references</summary>

The [Scottish Government domestic technical handbook (2026)](https://www.gov.scot/binaries/content/documents/govscot/publications/advice-and-guidance/2026/03/building-standards-technical-handbook-domestic-april-2026-pdf/documents/building-standards-technical-handbook-domestic-april-2026-pdf/govscot%3Adocument/Building%2BStandards%2BTechnical%2BHandbook%2B-%2BDomestic%2B%2528April%2B2026%2529.pdf#page=393) gives an example of increasing ventilation at 1,000 ppm. AirWise uses that reference and a 100 ppm earlier Study trigger. See also [HSE guidance on interpreting CO₂ readings](https://www.hse.gov.uk/ventilation/using-co2-monitors.htm) and [Energy Saving Trust guidance on ventilation heat loss](https://greenheattoolkit.energysavingtrust.org.uk/t/heat-pump-installers-toolkit/heat-pump-system-design/heat-loss-calculations-detailed-guidance/).

</details>
