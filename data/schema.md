# Data dictionary

## site.csv (one row per device deployment)
| Column | Type | Units / allowed values | Required |
|---|---|---|---|
| submission_id | text | same as the folder name | yes |
| contributor_id | text | short ID or GitHub username (no real name needed) | yes |
| device_id | text | your label for the device | yes |
| country | text | e.g. Nigeria | yes |
| state | text | e.g. Kwara | yes |
| lga | text | local government area | no |
| setting | text | urban / peri-urban / rural | yes |
| room_type | text | kitchen / living room / bedroom / store / other | yes |
| cooking_fuels | text | semicolon list: lpg; kerosene; firewood; charcoal; electric; other | yes |
| generator_nearby | text | none / outside / attached / indoor | yes |
| sensor_model | text | commercial model, or "lab-made ZnO", "lab-made SnO2" | yes |
| sensing_material | text | SnO2 / ZnO / other / unknown | yes |
| dopant | text | e.g. Pd, Pt, none, unknown | no |
| fabrication_method | text | commercial / sol-gel / spray pyrolysis / hydrothermal / chemical bath / sputtering / other | yes |
| firmware_version | text | git commit or release tag | yes |
| r_load_ohm | number | ohm | yes |
| r0_ohm | number | clean-air baseline, ohm | no |
| reference_meter | text | make and model, or none | yes |
| reference_calibration_date | date | YYYY-MM-DD | no |
| start_date | date | YYYY-MM-DD | yes |
| end_date | date | YYYY-MM-DD | yes |
| consent_obtained | text | yes / no (must be yes) | yes |

## log.csv (time series)
| Column | Type | Units / allowed values | Required |
|---|---|---|---|
| timestamp_utc | datetime | ISO 8601, e.g. 2026-12-05T08:30:00Z | yes |
| vout_v | number | volts | yes |
| rs_ohm | number | ohm | yes |
| response | number | S = R0/Rs | yes |
| state | text | WARMUP / NORMAL / WARNING / ALARM / FAULT | yes |
| temperature_c | number | °C | no |
| rh_percent | number | % relative humidity | no |
| ref_co_ppm | number | ppm from reference meter | no |
| ref_lel_percent | number | % LEL from reference meter | no |
| activity | text | none / cooking / generator / kerosene / mosquito_coil / cleaning / smoking / other | no |
| quality_flag | integer | 0 good, 1 warm-up, 2 interference, 3 fault, 4 no reference | yes |
| notes | text | free text | no |
