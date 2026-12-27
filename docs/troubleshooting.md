# Troubleshooting

Some of these problems came up while building the project; the others are cases the programs check for.

| Symptom | Check / do |
|---|---|
| The computer does not see the board | Install the CP210x USB driver, then select the new COM port in the Arduino IDE. |
| `OneWire.h: No such file or directory` | Install the missing library from the Library Manager. |
| `secrets.h yok` (secrets.h is missing) error | Copy `secrets.example.h` to `secrets.h`. |
| Upload stops halfway (`Serial data stream stopped`, `No more data to read`) | Try another USB port; that solved it in this project. Set the upload speed to 115200. |
| Windows shows a USB overcurrent warning | Unplug at once. There may be a short circuit or a faulty part; do not try other ports. In this project an FT232 board gave this warning even on its own and was retired. |
| The panel address does not appear | With the Serial Monitor open, press EN and wait 15–20 seconds. The network must be 2.4 GHz. |
| The fan or pump runs while the relay is off | The red wire is on NC. Cut the power and move it to the NO terminal of the same group. |
| The pump runs instead of the fan | The fan belongs on IN2 / GPIO17 and the pump on IN1 / GPIO16. |
| The fan or pump runs briefly when the board starts | In ESP32 core 3.x, a `digitalWrite` before `pinMode` is ignored, so a relay that switches on with LOW is pulled in at startup. The code in this repository fixes it with `gpio_set_level`. |
| The TFT lights up but stays blue or speckled | First try the **TFT ekranı yeniden başlat** (Restart TFT screen) button in the web panel. If that helps, the cause is the power supply at startup. If not, replace the SCK, SDA, CS, A0 and RESET wires and test with `02_TftTesti`. |
| The LED keeps flashing | Its light is reaching the BH1750. Turn the LED away from the sensor. |
| `Kamera baslatilamadi` (Camera could not start, for example `0x105`) | Reseat the camera ribbon cable and close its latch; check the 5 V supply. |
| The panel says **Kamera bağlı değil** (Camera not connected) | The camera and the main board must be on the same Wi-Fi. Press RST on the camera and wait 30 seconds. The program does not start if the IO0–GND wire is still in place. |
| The tracking program cannot reach the main board | Enter the IP address shown on the TFT in the program's **Ayarlar** (Settings) section. |
| The panel says water was given but moisture did not rise | Moisture did not go up after three waterings. The tank may be empty, the hose may have come off, the sensor may be where the water does not reach, or the watering time may be too short for the pot. Fix it, then press **Kontrol ettim, kilidi aç** (I checked, unlock). |
| The panel says the sensor does not seem to be in the soil | The sensor is in the air or the soil is completely dry. Push it into the soil; if the soil is very dry, water once by hand. |
| Water flows although the pump has stopped | The end of the hose is below the water level. Raise it. |
| The board restarts or the screen breaks up when the pump or fan starts | The 5 V line is dropping. Connect the fan and pump wires directly to the end of the adapter instead of the breadboard, and replace loose wires. |
