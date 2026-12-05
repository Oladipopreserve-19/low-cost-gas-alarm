# Open household gas sensor database (Nigeria and beyond)

There is no public database of low-cost gas sensor readings from Nigerian homes. This folder is the start of one. Anyone who builds the alarm (or tests any low-cost MOS sensor) can add their data, so that calibration curves, false-alarm rates and, later, machine-learning methods can be developed from real household conditions instead of laboratory air.

## What to submit
Each submission is one folder in `data/submissions/` named `YYYYMMDD_<contributor-id>_<device-id>/`, containing:

| File | Content | Template |
|---|---|---|
| `site.csv` | One row describing the device, sensor and location (no exact address) | `templates/site_template.csv` |
| `log.csv` | The time series logged by the device, plus reference meter readings and notes | `templates/field_log_template.csv` |
| `README.md` (optional) | Anything else: photos of the setup, problems, how the reference meter was calibrated | none |

Column meanings and units are defined in `schema.md`. Check a submission before sending it:
```bash
python3 tools/validate_submission.py data/submissions/<your-folder>
```

## How to submit
- **GitHub users:** fork the repository, add your folder, and open a pull request. The automatic checks will run the validator.
- **No GitHub account:** open a "Data submission" issue and attach the files, or email them to the maintainer; they will be added for you and you will be credited.

## Privacy and consent
- Never record names, phone numbers, exact addresses or GPS coordinates. Location is given only as country, state and local government area (LGA).
- Get the household's consent before installing a device, and tell them the data will be public.
- Data from Nigerian households must be handled in line with the Nigeria Data Protection Act 2023.

## Licence and credit
Data in this folder are released under **CC BY 4.0**: anyone may reuse them with credit. Contributors are listed in `CONTRIBUTORS.md` and in each dataset release, and will be offered co-authorship on any data paper built mainly on their submissions.

## Quality flags
Each row of `log.csv` has a `quality_flag`: `0` good, `1` warm-up, `2` suspected interference (cooking, alcohol, spray), `3` sensor fault, `4` reference meter missing. Do not delete bad rows; flag them.

## Safety
Never create a gas leak or run a generator indoors to produce data. Record what happens in normal household use, and use only small, controlled butane tests in a ventilated space for bench checks.
