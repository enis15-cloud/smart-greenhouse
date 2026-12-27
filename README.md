# Smart Greenhouse (ESP32)

[Türkçe](README.tr.md)

An ESP32 project that measures a plant's soil, air and light, shows the values on a small TFT screen and in a web browser, waters the plant when the soil gets dry, and tracks its growth with a camera. It is being built as a prototype for an Erasmus project.

![Web panel](docs/web-panel.png)

<img src="docs/tft-screen.png" alt="TFT screen" width="320">

*Web panel and TFT screen. The images come from a simulation and the values are examples. The user interface is in Turkish.*

## What it does

- Measures air temperature, air humidity, soil temperature, soil moisture and light.
- Shows the values on the TFT screen and in any browser on the same Wi-Fi network.
- Switches a fan on and off according to the selected plant (Arabidopsis, Setaria, sorghum or your own settings).
- Waters the plant with a pump when the soil gets dry and stops when it is moist enough.
- Turns an LED on below 100 lux and off at 150 lux.
- Lets you control the fan, LED and pump by hand from the web panel.
- Shows the ESP32-CAM image in the same panel. A program on your computer records the plant's growth, height and yellowing.

The pump never waters automatically until the soil moisture sensor has been calibrated. Rules and calibration: **[docs/watering.md](docs/watering.md)**

## Status

| Part | Status |
|---|---|
| Four sensors, TFT and web panel | An earlier version worked on the real board |
| Switching the fan, LED and pump | Worked on the real board with separate test sketches |
| New main program that combines everything | Compiled, all steps tested in simulation; not yet tested on the board |
| ESP32-CAM and plant tracking | Compiled, tested in simulation with real plant photos; not yet tested on the board |
| Automatic watering | Tested in simulation with a virtual pot and fault cases; not yet tested in real soil |

## Circuit

![Wiring diagram](docs/wiring-diagram.png)

Step-by-step assembly: **[docs/wiring.md](docs/wiring.md)**

## Parts

- ESP32 development board (ESP32-WROOM-32, CP2102 USB)
- DS18B20 waterproof temperature probe (soil temperature) and a 4.7 kΩ resistor
- Capacitive soil moisture sensor v1.2
- DHT11 module, 3 pins (air temperature and humidity)
- BH1750 / GY-302 light sensor
- 1.8" ST7735 TFT screen, 128×160, and a 220 Ω resistor
- 5 V 2-channel optocoupled relay module
- 5 V fan and mini submersible water pump
- Ordinary LED and a 330 Ω resistor
- 1000 µF capacitor (10 V or 16 V)
- ESP32-CAM (AI Thinker); an Arduino Uno, a 4.7 kΩ and a 10 kΩ resistor to program it
- 5 V 2 A adapter, breadboard, jumper wires

## Setup

1. Install the **esp32 (Espressif Systems)** board package in the Arduino IDE. The code was compiled with version 3.3.12.
2. Install these from the Library Manager (choose *Install All* if asked about dependencies):
   - BH1750 (Christopher Laws)
   - OneWire
   - DallasTemperature
   - DHT sensor library (Adafruit)
   - Adafruit GFX Library
   - Adafruit ST7735 and ST7789 Library
3. In the `SeraPanel` folder, copy `secrets.example.h` to **`secrets.h`** and enter your own 2.4 GHz Wi-Fi details.
4. Open `SeraPanel/SeraPanel.ino`. Select **ESP32 Dev Module** as the board and **115200** as the upload speed.
5. Upload over USB with the adapter disconnected.
6. Open the Serial Monitor at **115200 baud** and press the **EN** button on the board. Open the address on the `Panel adresi:` (panel address) line in a browser on the same network. The address is also shown at the top right of the TFT screen, and `http://sera.local` works on many devices.

The sensors and the TFT keep working without Wi-Fi.

## Camera and plant tracking

![Plant tracking](docs/plant-tracking.png)

*Plant photo: Danforth Center PlantCV tutorial data, CC BY 4.0.*

Setup, calibration and measurement accuracy: **[docs/camera.md](docs/camera.md)**

## Folders

| Folder | Contents |
|---|---|
| `SeraPanel/` | Main program: four sensors, TFT, web panel, fan, LED and watering. Plant settings are in `bitkiler.h` |
| `SeraKamera/` | ESP32-CAM program |
| `bitki-takip/` | Plant growth tracking that runs on your computer (Python) |
| `ornekler/01_DortSensorTesti` | Prints the four sensors to the Serial Monitor only |
| `ornekler/02_TftTesti` | Tests the screen with colors and text |
| `ornekler/03_RoleTesti` | Switches the two relays in turn. **The pump also runs if it is connected** |
| `ornekler/04_FanKontrol` | Fan and TFT driven by the DHT11 temperature |
| `ornekler/05_FanLedSensor` | Four sensors, TFT, fan and LED together (no web panel) |
| `docs/` | Wiring, watering, camera and troubleshooting (Turkish versions in `docs/tr/`) |

## Good to know

- The soil moisture percentage is relative to your own dry and wet readings. Until you calibrate, the **raw value** is shown.
- **The end of the hose must be higher than the water level in the tank.** Otherwise water keeps flowing even after the pump stops.
- The web panel and the camera have no password and are meant for a local network only. Do not expose them to the internet.
- The fan cools only if the outside air is cooler. The LED thresholds are trial values.

## To do

- [ ] Test the new main program on the real board
- [ ] Calibrate soil moisture with our own pot and tune the watering time
- [ ] Teach the camera our own plant and track it over a longer period

Stuck? See **[docs/troubleshooting.md](docs/troubleshooting.md)**
