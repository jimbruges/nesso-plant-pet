# Plant Tamagotchi — Nesso N1

A Monstera plant character for the Nesso N1 that reacts to real soil moisture, temperature, and humidity.

## Features

- **Monstera pixel art** with fenestrated leaves, glossy highlights, and independent leaf sway
- **Mood system** driven by soil moisture, temperature, and humidity
- **3 display modes**: Always On, Auto Sleep, Data View (cycle with KEY2)
- **Calibration** for accurate soil moisture readings
- **Deep sleep** with PIR motion wake

## Mood States

| Mood | Condition | Animation |
|------|-----------|-----------|
| Happy | Soil in sweet spot, temp/humidity OK | Perked leaves, glossy highlights, blush cheeks |
| Thirsty | Soil below calibrated dry point | Leaves droop, yellow-green tint |
| Soggy | Soil above calibrated wet point | Dark leaves, water droplets drip |
| Cold | Temperature below 15C | Leaves curl, shiver, ice crystals |
| Hot | Temperature above 30C | Leaves wilt, steam wisps, panting |
| Dry Air | Humidity below 30% | Crispy brown leaf edges |
| Sleeping | Sensor in air (not in soil) | Plant hidden, sleeping face on pot |
| No Probe | Soil sensor hardware failure | X eyes, aerial roots |

## Buttons

| Button | Action |
|--------|--------|
| KEY1 short press (<2s) | Calibrate wet — water droplets animation |
| KEY1 double-click | Calibrate air — "AIR CAL" flash (probe in air, not in soil) |
| KEY1 long press (2-5s) | Calibrate dry — "DRY CAL" flash |
| KEY1 very long press (>5s) | Reset calibration — "RESET CAL" flash |
| KEY2 | Cycle display modes |

## Calibration

The soil sensor reads capacitance in picofarads (pF). Different soils and probe depths give different baseline values, so calibration is needed for accurate mood readings.

**Default calibration** (before first calibration):
- Air: 7 pF
- Dry soil: 8 pF
- Wet soil: 12 pF

### How to calibrate

1. **Wait 20 seconds** after watering before calibrating wet
2. **Short press KEY1** — calibrates the current reading as "wet soil". Water droplets will appear on screen.
3. **Double-click KEY1** — calibrates the current reading as "in air" (probe out of soil). "AIR CAL" will flash on screen. Use this when the sensor is sitting in open air so the plant correctly shows its sleeping/air state.
4. **Long press KEY1** (hold 2-5s) — calibrates the current reading as "dry soil". "DRY CAL" will flash on screen.
5. **Very long press KEY1** (hold >5s) — resets to factory defaults. "RESET CAL" will flash on screen.

### When to recalibrate

- First time setup
- After repotting or changing soil
- If the plant is always showing the wrong mood
- After moving the probe to a different position in the pot

Calibration values are saved between deep sleep cycles (RTC memory). A full power cycle or flash erase resets to defaults.

## Sensor Notes

- **Soil**: CY8CMBR3 capacitive sensor via I2C (Grove port)
- **Temperature/Humidity**: DHT11 on Grove port
- **PIR**: Connected to GPIO2, triggers deep sleep wake
- **Buzzer**: GPIO11, plays mood chimes

## Build & Flash (for agents)

- **Board FQBN**: `esp32:esp32:arduino_nesso_n1`
- **Upload port**: `/dev/cu.usbmodem2101` (ESP32-C6, Nesso N1)
- **Compile**: `arduino-cli compile --fqbn esp32:esp32:arduino_nesso_n1`
- **Upload**: `arduino-cli upload -p /dev/cu.usbmodem2101 --fqbn esp32:esp32:arduino_nesso_n1`

Always compile before uploading. After editing plant/leaf rendering, verify the build succeeds and then upload to confirm it runs on the device.

## Resources (for agents)

Start here when working on this project:

- **`nesso-plant-tamagotchi.ino`** — Arduino entry point; `setup()`/`loop()`, sensor reads, mood selection, mode cycling, deep sleep.
- **`tamagotchi.cpp` / `tamagotchi.h`** — Plant and character rendering: `drawMonsteraLeaf()`, stem/leaf layout, mood-driven animation. This is where leaf silhouette, colors, and poses live.
- **`config.h`** — Pins, mood thresholds (temp/humidity/soil), timing constants, and display dimensions (`DISP_W` = 135, `DISP_H` = 240).
- **`monstera-leaves.svg`** — Reference art for the Monstera leaf shape (visual guide only, not compiled into the sketch).

### Key constraints / decisions

- Display is 135×240; the plant is drawn into an `M5Canvas sprite(&M5.Display)` using `fillEllipse`, `fillTriangle`, and `drawLine`.
- Plant leaves use a **fixed green palette** independent of mood; mood is expressed through face, animation, droop, and overlays.
- `MOOD_THIRSTY` (dry soil) uses a separate brown/olive leaf palette (`MONSTERA_DRY_LEAF_COLOR` / `MONSTERA_DRY_HIGHLIGHT`); the stem stays green in all moods.
- The stem is drawn past the pot top (`plantBot` +18) so the pot covers its base with no gap.
- Monstera leaves should read as broad, lobed, fenestrated shapes — prefer rounded sinus gaps over long triangular edge cuts.
