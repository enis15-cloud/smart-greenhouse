# Plant selection and watering

## Plant settings

Choose your plant from the **Yetiştirdiğin bitki** (Your plant) list in the web panel. The choice is kept when the board is switched off.

| Plant | Suitable daytime temperature | Fan on / off | Watering starts / stops | One watering |
|---|---|---|---|---|
| Arabidopsis | 21–24 °C | 25 / 23 °C | 30% / 60% | 1 s |
| Setaria (green foxtail) | 28–31 °C | 32 / 30 °C | 40% / 70% | 2 s |
| Sorghum | 26–34 °C | 34 / 32 °C | 30% / 60% | 3 s |
| Kendi bitkim (My own plant) | you enter it | 30 / 28 °C | 35% / 65% | 2 s |

The **temperatures** come from growing guides and papers:
- Arabidopsis: [Danforth Center Arabidopsis protocol](https://www.danforthcenter.org/app/uploads/2020/02/Arabidopsis.pdf). The same guide advises against overwatering and suggests letting the soil dry before watering again.
- Setaria: [Acharya et al. 2017](https://www.frontiersin.org/journals/plant-science/articles/10.3389/fpls.2017.02172/full), 28 °C by day in the greenhouse and 31 °C in the growth chamber.
- Sorghum: [Prasad et al. 2015](https://pmc.ncbi.nlm.nih.gov/articles/PMC4594118), leaf growth stage.

The **moisture limits and watering times** do not come from a source; they are starting values. The percentage scale is specific to your sensor and soil. Watch your plant and, if needed, change them with the **Kendi bitkim** option.

## First setup

1. **Measure the pump.** Put the hose in a glass, press **Şimdi sula** (Water now) and measure the water. In a small pot (100–200 ml), one watering should not exceed 10–20 ml. Change **Süre** (Duration) if needed.
2. **Dry value.** Wipe the sensor, hold it in the air and press **Kuru değeri kaydet** (Save dry value).
3. **Wet value.** Push the sensor into the pot (only up to the line, with the electronics outside), water the soil well, wait 10 minutes and press **Islak değeri kaydet** (Save wet value).
4. Place the end of the hose a few centimeters from the sensor and **above the water level in the tank**.

Automatic watering starts by itself once calibration is done. Choose **Kapalı** (Off) if you do not want it.

## How it waters

1. If soil moisture stays below the lower limit for 2 minutes, the pump runs for the set time.
2. The program waits 10 minutes for the water to spread, then measures again.
3. This repeats until the upper limit is reached.

If the air has reached the plant's fan temperature, watering starts 5 points earlier. If the soil is below 10 °C, watering waits.

## Safety limits

- A separate timer switches the pump off, so the time does not get longer even if the program hangs.
- If moisture does not rise after three waterings, the system locks and shows a warning in the panel.
- There are at most 12 waterings a day. Manual watering counts too, and the counter survives a power cut.
- There is no automatic watering if the sensor is disconnected, in the air or not calibrated.

If the relay contact sticks or the hose stays below the water level, the software cannot stop the water. Stay nearby for the first few days and put only as much water in the tank as could spill without causing damage.
