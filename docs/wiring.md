# Wiring

> Unplug the adapter from the wall and the USB cable from the computer before you connect or remove any wire.

## Order of assembly

The main program (`SeraPanel`) is uploaded once at the start and stays the same in every step. Parts that are not connected show `--`, and the program keeps running.

### Step 1: sensors

![Sensors](step-1-sensors.png)

**Check:** Plug in USB and upload the program. Temperature, humidity, soil and light values should appear in the Serial Monitor.

### Step 2: screen and LED

![Screen and LED](step-2-screen-led.png)

**Check:** The screen should show the values. The LED should turn on when you cover the BH1750 with your hand.

### Step 3: adapter, relay, fan and pump

![Power and relay](step-3-power-relay.png)

**Check:** First put the pump hose into a container. Unplug USB and plug in the adapter. The fan and pump must not run at startup. If they do, unplug at once: the red wire is on NC and has to move to NO. Press **Aç** (On) for the fan in the web panel and it should spin. Test the pump in a container full of water: **Şimdi sula** (Water now) should run it for a few seconds and then stop it.

### Step 4: camera

Upload the camera program first, then connect the camera to the greenhouse circuit. Details: [camera.md](camera.md)

![Camera power](step-4-camera.png)

**Check:** Plug in the adapter and wait about half a minute. The image should appear in the **Kamera** (Camera) section of the web panel.

### Full diagram

![Full wiring diagram](wiring-diagram.png)

## Sensors

All of them run on **3.3 V** and share a common GND.

| Part | Pin | ESP32 |
|---|---|---|
| DS18B20 | Yellow (data) | GPIO32 |
| DS18B20 | Red / Black | 3V3 / GND |
| Capacitive soil moisture | AOUT | GPIO34 |
| Capacitive soil moisture | VCC / GND | 3V3 / GND |
| DHT11 module | S | GPIO33 |
| DHT11 module | + / − | 3V3 / GND |
| BH1750 | SDA | GPIO21 |
| BH1750 | SCL | GPIO22 |
| BH1750 | VCC / GND | 3V3 / GND |
| BH1750 | ADDR | GND (address 0x23) |

A **4.7 kΩ** resistor goes between the DS18B20 data line and 3V3.

## TFT screen (1.8" ST7735)

| TFT | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| CS | GPIO27 |
| RESET | GPIO25 |
| A0 (DC) | GPIO26 |
| SDA (MOSI) | GPIO23 |
| SCK | GPIO18 |
| LED | 3V3 through 220 Ω |

The **SDA** pin of the TFT is not the SDA line of the BH1750. Do not join them. The SD card pins stay unconnected.

## LED

GPIO19 → 330 Ω (or 220 Ω) → long leg of the LED. The short leg goes to GND.

## Relay, fan and pump

The relay inputs **switch on with LOW**. The **yellow jumper** on the board must be **removed**. If it stays on, the 5 V and 3.3 V lines are joined.

| Relay board | Connection |
|---|---|
| JD-VCC | Adapter +5 V |
| VCC (in the group of four) | ESP32 3V3 |
| GND | Common GND |
| IN1 | GPIO16 (pump) |
| IN2 | GPIO17 (fan) |

| Terminal | Fan (channel 2) | Pump (channel 1) |
|---|---|---|
| COM (middle) | Adapter +5 V | Adapter +5 V |
| NO | Red wire of the fan | Red wire of the pump |
| NC | Empty | Empty |
| Black wire | Common GND | Common GND |

Do not run the pump dry. Keep the end of the hose above the water level in the tank, or water keeps flowing after the pump stops. Keep the boards and the adapter above the water, where nothing can splash on them. The pump was tried at 5 V, but its voltage and current ratings have not been confirmed from product data. A protection diode across the pump terminals, reversed (striped end to +), is recommended; the current circuit does not have one.

## Power

| Part | Highest current (approx.) |
|---|---|
| ESP32 | 0.5 A (short Wi-Fi peaks) |
| ESP32-CAM | 0.3 A |
| Two relay coils | 0.15 A |
| Fan | 0.1 A (from its label) |
| Screen and LED | 0.06 A |
| Pump | about 0.2 A (estimate, not measured) |
| **Total** | **about 1.3 A; the adapter supplies 2 A** |

| Adapter | Goes to |
|---|---|
| +5 V | ESP32 **VIN**, relay **JD-VCC**, relay **COM** terminals |
| − | Common GND |

- The 1000 µF capacitor goes between 5 V and GND, with the striped leg to GND. Do not reverse it.
- **Do not run the fan and pump +5 V and GND wires through the breadboard. Connect them directly to the terminal at the end of the adapter.** In simulation, with loose breadboard contacts, the shared line dropped to 4.0–4.2 V when the pump started; with separate wires it stayed at 4.35–4.4 V. Such drops can restart the board or corrupt the screen. The capacitor alone is not enough.
- **Never connect the adapter's +5 V to the 3V3 pin or to the sensors' 3.3 V line.**
- If the adapter cable has been cut, measure which wire is plus and which is minus before connecting it. Do not trust the wire color.
- When you upload over USB, unplug the adapter and disconnect the wire going to VIN. Do not use both at the same time.
