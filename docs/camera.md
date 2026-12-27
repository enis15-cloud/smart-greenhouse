# Camera and plant tracking

The ESP32-CAM takes the photo. The program on your computer separates the plant from the background and measures it. There is no wire between the camera and the main board; they find each other on the same Wi-Fi network.

## 1. Upload the camera program

![Upload with an Uno](step-4-camera-upload.png)

- In the `SeraKamera` folder, copy `secrets.example.h` to `secrets.h` and enter your Wi-Fi details.
- Board in the Arduino IDE: **AI Thinker ESP32-CAM**. No extra library is needed.
- **Do not leave out the 4.7 kΩ and 10 kΩ resistors.** The Uno's signal is 5 V and the camera's is 3.3 V. If you have only one 4.7 kΩ resistor, borrow the one from the DS18B20 while the greenhouse circuit has no power, then put it back.
- Do not use 1 kΩ + 2 kΩ: together with the Uno R3's internal resistor, the signal can become too weak.
- If it hangs at `Connecting......`, check the IO0–GND wire and press RST while the text is being printed.
- Do not use a USB–serial adapter that triggers a USB overcurrent warning.

When the upload is finished, connect the camera to the 5 V line as shown in [step 4](wiring.md).

## 2. Place the camera

- Keep the camera and the pot **fixed**. If either one moves, you have to teach the plant again.
- Put a flat, matte surface that is **not green** behind the plant (white or gray cardboard works well).
- Leave room in the frame for the plant to grow. The larger the leaves are in the image, the more accurate the measurement.

## 3. Start the tracking program

Python 3 must be installed. In the `bitki-takip` folder, double-click **`Baslat.bat`** (Windows). Your browser opens `http://localhost:8000`. On other systems:

```
pip install -r requirements.txt
python bitki_takip.py
```

If it says it cannot reach the main board, enter the IP address from the top right of the TFT screen under **Ayarlar** (Settings).

## 4. Teach the plant (calibration)

1. Press **Bitkiyi tanıt** (Teach the plant).
2. Click the middle of different leaves 3–6 times.
3. If the pot or other green things in the background get mixed in, drag a frame around the plant.
4. Press **Kaydet** (Save). The purple line should follow the edges of the leaves. If it does not, try again.

After that, the program takes 5 photos every 30 minutes and measures their average. Records go to `bitki-takip/kayitlar`; `olcumler.csv` opens in Excel. Nothing is measured in the dark.

The program does not judge whether the plant is healthy. It only measures visible change.

## How accurate is it?

The method was tuned and tested on real plant photos. The photos were first reduced to ESP32-CAM quality: 800×600, blur, noise, shifts in color and light, JPEG compression. It has not been tested with a real ESP32-CAM yet.

| Plant | Area error (average) | Variation between measurements | Height error |
|---|---|---|---|
| Broad leaves, from above (Arabidopsis, 4 photos) | up to 2% | ±1–3% | below 1% |
| Thin leaves, from the side (Setaria, 4-day series) | 0–8% too high | ±5–10% | 0–4% |
| Sorghum, from the side (check) | 2% | ±8% | 10% (dry thin tips) |

- **Growth:** For Setaria, the real increase over 3 days was 43% and the measured average was 54% (±13 points). The direction is right, but the amount is overstated for thin leaves.
- **Yellowing:** 10%, 25% and 50% of the leaves in Arabidopsis photos were turned yellow artificially; the program measured 9%, 22–23% and 46–47%.

Look at the trend over several days, not at a single measurement.

Photos: Donald Danforth Plant Science Center, PlantCV tutorial data (CC BY 4.0).
