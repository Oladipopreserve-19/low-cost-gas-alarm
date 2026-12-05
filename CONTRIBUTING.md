# Contributing

This project welcomes researchers, students, engineers and households. There are three ways to help.

## 1. Share data (most needed)
There is no public database of low-cost gas sensor readings from Nigerian homes. Build a device, run it in a home or lab, and submit the logs following `data/README.md`. You do not need to write code. Contributors are credited in every data release and offered co-authorship on data papers built mainly on their data.

## 2. Test and improve the hardware
- Report what worked and what failed with your board and sensor (open a "Bug or hardware problem" issue).
- Share your calibration fit from `tools/calibrate.py` together with the data behind it.
- Lab-made ZnO or SnO2 films are especially welcome; describe the recipe in your submission README.

## 3. Improve the code
- Fork, create a branch, make the change, and open a pull request.
- Keep the alarm logic in `alarm_logic.h` free of hardware code and add a unit test for every change.
- All tests must pass: `cd test && g++ -std=c++17 -Wall -I../firmware/gas_alarm test_alarm_logic.cpp -o t && ./t`, `python3 tools/test_calibrate.py`, `python3 tools/test_validate.py`.
- Never weaken a safety behaviour (warm-up lockout, ALARM cannot be silenced, fault reporting) without discussion in an issue first.

## Open questions we would like help with
- Humidity compensation for tropical kitchens
- Low-power heater operation for homes with frequent grid outages
- Telling CO from LPG and cooking vapours with two or more sensors
- Low-cost reference measurements for calibration in Nigerian laboratories

## Conduct
Be respectful and patient. Many contributors are new to open source. Personal data about households must never be posted.

## Licences
Code: MIT. Data in `data/`: CC BY 4.0. By contributing you agree your contribution is released under these licences.
