# Open-source low-cost household gas alarm (ESP32 + metal oxide sensor)

Prototype firmware for a household CO / LPG alarm built from a metal oxide (MOS) gas sensor, an ESP32 board and a buzzer. The buzzer works with no Wi-Fi. When Wi-Fi is available, alerts are also pushed to phones through [ntfy](https://ntfy.sh), an open-source notification service that needs no account, SMS gateway or paid API.

**This is a research prototype, not a certified safety device. Do not use it as the only protection in a home.**

## Features
- Converts the sensor voltage to sensor resistance (Rs) and response S = R0/Rs
- Warm-up period before any alarm
- Slow baseline (R0) tracking for drift, which does not "learn" a real leak
- Two levels (WARNING, ALARM) with debounce and hysteresis to cut false alarms
- Sensor fault detection (open or shorted sensor)
- Silence button for WARNING and FAULT (ALARM cannot be silenced)
- Phone alerts through ntfy, plus a daily heartbeat
- Optional humidity correction and ppm estimate, both off until you calibrate them
- CSV output on the serial port for logging and calibration

## Hardware
| Part | Notes |
|---|---|
| ESP32 DevKit | Any ESP32 with an ADC1 pin |
| MOS gas sensor module | e.g. a module with a SnO2 sensor for LPG or CO, or your own ZnO/SnO2 thin film on a substrate with a heater |
| Load resistor RL | Usually on the module; measure it and set `R_LOAD` |
| Voltage divider | 10 kΩ / 10 kΩ so a 5 V sensor output (max 2.5 V at the pin) stays inside the ESP32 ADC range |
| Active buzzer + NPN transistor | Driven from GPIO25 |
| LED | GPIO2 (on-board on most boards) |
| 5 V supply with battery backup | The heater needs steady power; plan for grid outages |

Wiring:
```
5V ──── sensor heater + sensing element ──┬── RL ── GND
                                          │
                                       Vout ── 10k ──┬── GPIO34
                                                     10k
                                                     │
                                                    GND
GPIO25 ── 1k ── NPN base;  buzzer between 5V and collector;  emitter to GND
```

## Build and flash
1. Install the Arduino IDE and the ESP32 board package (Espressif).
2. Open `firmware/gas_alarm/gas_alarm.ino`.
3. Edit `config.h`: pins, `R_LOAD`, `DIVIDER_RATIO`, and optionally Wi-Fi and `NTFY_TOPIC`.
4. Upload, then open the Serial Monitor at 115200 baud.
5. To get alerts, install the ntfy app on your phone and subscribe to the same topic.

## Calibrate against a reference meter
Log the device next to a calibrated CO or gas meter, put both readings in one CSV (`response`, `ref_ppm`), then:
```bash
python3 tools/calibrate.py my_calibration.csv --warn-ppm <level> --alarm-ppm <level>
```
It prints `CAL_A`, `CAL_B` and the matching thresholds for `config.h`.

## Open database and collaboration
There is no public database of low-cost gas sensor data from Nigerian homes yet. The `data/` folder is the start of one: anyone can add field or bench data using the templates and validator. See `data/README.md` and `CONTRIBUTING.md`. Data are CC BY 4.0 and contributors are credited.

## Run the logic tests on a computer
The alarm logic is in `alarm_logic.h` with no hardware dependencies.
```bash
cd test && g++ -std=c++17 -Wall -I../firmware/gas_alarm test_alarm_logic.cpp -o t && ./t
```
Expected: `30 passed, 0 failed`. Python tools: `python3 tools/test_calibrate.py` and `python3 tools/test_validate.py`. All tests run automatically on GitHub for every change.

## Test plan for the prototype
1. **Burn-in.** Power a new sensor for 24 to 48 hours before calibration.
2. **Clean-air baseline.** Log Rs outdoors or in a ventilated room; set `R0_FIXED` if you want a fixed baseline.
3. **Bench test.** In a sealed box, release a small, measured amount of butane from a lighter (unlit), well away from any flame. Check that WARNING and ALARM trigger and then clear when the box is aired.
4. **Calibration.** Place the device next to a calibrated CO or LEL meter. Record S against the meter reading, fit C = a·S^b, and set `CAL_A`, `CAL_B` and the thresholds from that data.
5. **Humidity.** Repeat clean-air logging at different humidity (for example a bathroom after a shower) and record false alarms. Set the humidity factor only if you add an RH sensor and measure it.
6. **Field test.** Run for several weeks in a kitchen; log the CSV and count false and missed alarms against the reference meter.

Safety for testing: never test with an open flame, never run a generator indoors to test CO, and do the butane test outdoors or in a ventilated space.

## Known limitations
- The firmware has not yet been compiled and tested on a physical ESP32; only the alarm logic has been tested on a computer.
- Thresholds and the ppm curve must be calibrated against a reference meter; the defaults are starting points only.
- If the device is switched on during a leak, the automatic baseline learns the polluted air. Set `R0_FIXED` from a clean-air measurement for real use.
- A single MOS sensor cannot tell CO from LPG, alcohol or cooking vapours.
- Humidity correction is written but needs an RH sensor and its own calibration.
- The heater draws continuous power; battery life during grid outages has not been measured.
- Anyone who knows the ntfy topic name can read the alerts; use a long random topic or a self-hosted server.
- Sending an alert blocks the program for up to a few seconds; the buzzer stays on during an ALARM.

## Data and privacy
Alerts contain only the device name and state. If you log data to a server in Nigeria, follow the Nigeria Data Protection Act 2023.

## Licence and citation
Code: MIT (see `LICENSE`). Data in `data/`: CC BY 4.0. Citation details: `CITATION.cff`. Archived on Zenodo: https://doi.org/10.5281/zenodo.24855858 (all versions; v0.1.0 is https://doi.org/10.5281/zenodo.24855859).
