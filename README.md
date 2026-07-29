# Plant Tamagotchi — Nesso N1

A Monstera plant character for the Nesso N1 that reacts to real soil moisture, temperature, and humidity.

## Features

- **Monstera pixel art** with fenestrated leaves, glossy highlights, and independent leaf sway
- **Mood system** driven by soil moisture, temperature, and humidity
- **5 display modes**: PIR+Audio, PIR+Mute, Always On+Audio, Always On+Mute, Zigbee Only (cycle with KEY2)
- **Zigbee reporting**: 30s while awake, hourly timer wake from deep sleep
- **Calibration** for accurate soil moisture readings
- **Deep sleep** with PIR motion wake

## Mood States

| Mood | Condition | Animation |
|------|-----------|-----------|
| Happy | Soil in sweet spot, temp/humidity OK | Perked leaves, glossy highlights, blush cheeks |
| Thirsty | Soil below calibrated dry point | Leaves droop, yellow-green tint |
| Soggy | Soil above calibrated wet point | Dark leaves, water droplets drip |
| Cold | Temperature below 10C | Leaves curl, shiver, ice crystals |
| Hot | Temperature above 30C | Leaves wilt, steam wisps, panting |
| Dry Air | Humidity below 40% | Crispy brown leaf edges |
| Sleeping | Sensor in air (not in soil) | Plant hidden, sleeping face on pot |
| No Probe | Soil sensor hardware failure | X eyes, aerial roots |

## Buttons

| Button | Action |
|--------|--------|
| KEY1 short press (<2s) | Calibrate wet — water droplets animation |
| KEY1 double-click | Calibrate air — "AIR CAL" flash (probe in air, not in soil) |
| KEY1 long press (2-5s) | Calibrate dry — "DRY CAL" flash |
| KEY1 very long press (>5s) | Reset calibration — "RESET CAL" flash |
| KEY2 short press (<5s) | Cycle display modes |
| KEY2 long press (>5s) | Zigbee factory reset |

## Display Modes

Cycle through modes with KEY2. The mode is shown as a 2-second flash on screen.

| Mode | Display | Audio | Sleep | Zigbee (awake) | Zigbee (asleep) |
|------|---------|-------|-------|----------------|-----------------|
| PIR + Audio | On when awake | Yes | After 10s | 30s | 1hr, screen stays off |
| PIR + Mute | On when awake | No | After 10s | 30s | 1hr, screen stays off |
| Always On + Audio | Always on | Yes | Never | 30s | N/A |
| Always On + Mute | Always on | No | Never | 30s | N/A |
| Zigbee Only | Never | No | Immediate | 30s | 1hr, timer-only (no PIR) |

**Zigbee Only** mode maximizes battery life: no display, no PIR wake, hourly timer wake to send zigbee data. On initial boot or mode switch, a cyan splash screen briefly shows "ZIGBEE ONLY / Reporting once per hour / Going to sleep..." before entering deep sleep.

## Calibration

The soil sensor reads capacitance in picofarads (pF). Different soils and probe depths give different baseline values, so calibration is needed for accurate mood readings.

**Default calibration** (before first calibration):
- Air: 8 pF
- Dry soil: 9 pF
- Wet soil: 20 pF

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
- **Build options**: `ZigbeeMode=ed,PartitionScheme=zigbee`
- **Upload port**: `/dev/cu.usbmodem1101` (ESP32-C6, Nesso N1 — port may vary, check `ls /dev/cu.usbmodem*`)
- **Compile**: `arduino-cli compile --fqbn esp32:esp32:arduino_nesso_n1:ZigbeeMode=ed,PartitionScheme=zigbee`
- **Upload**: `arduino-cli upload -p /dev/cu.usbmodem2101 --fqbn esp32:esp32:arduino_nesso_n1:ZigbeeMode=ed,PartitionScheme=zigbee`

Always compile before uploading. After editing plant/leaf rendering, verify the build succeeds and then upload to confirm it runs on the device.

## Coordinator Notes

### SLZB-06 (Hub Mode)

Tested with SLZB-06 on firmware 3.3.5 dev, running in **Hub mode** (not ZHA/Z2M/standalone).

- **Temperature** (cluster `0x0402`) and **humidity** (cluster `0x0405`) report correctly via endpoint 10.
- **Soil moisture** (cluster `0x0406`) reports correctly via endpoint 11.
- **Battery percentage** (cluster `0x0001`, attr `0x0021`) is sent by the device (both one-shot reports and configured automatic reporting) but the SLZB-06 hub mode firmware does not currently store or expose it. This is a coordinator-side limitation — the device is ZCL-compliant. If battery reporting is needed, use a different coordinator (e.g. ZHA, Zigbee2MQTT, or a ConBee II).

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
