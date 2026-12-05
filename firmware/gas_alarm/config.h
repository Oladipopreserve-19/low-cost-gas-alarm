// config.h : edit these for your build. Do not commit real Wi-Fi passwords.
#pragma once

#define DEVICE_NAME   "Kitchen gas alarm"

// ---- Wi-Fi and alerts (leave empty for offline, buzzer-only use) ----
#define WIFI_SSID     ""
#define WIFI_PASS     ""
#define NTFY_SERVER   "https://ntfy.sh"   // or your own self-hosted ntfy server
#define NTFY_TOPIC    ""                  // pick a long random topic name

// ---- Pins (ESP32 DevKit) ----
#define PIN_SENSOR    34   // ADC1 pin (ADC2 does not work while Wi-Fi is on)
#define PIN_BUZZER    25   // active buzzer via transistor
#define PIN_LED       2
#define PIN_BUTTON    0    // BOOT button doubles as silence button

// ---- Sensor circuit ----
#define SENSOR_VC      5.0f     // supply across sensor + load resistor (V)
#define R_LOAD         10000.0f // load resistor on the module (ohm); check yours
#define DIVIDER_RATIO  2.0f     // 10k/10k divider: 5 V max -> 2.5 V, inside the ESP32 ADC range (~3.1 V at 11 dB)
#define ADC_AVG        16
#define ADC_MAX_V      3.0f     // readings above this are treated as saturated

// ---- Timing ----
#define SAMPLE_MS        1000
#define WARMUP_SECONDS   180    // longer (24-48 h) burn-in is advised for a new sensor

// ---- Baseline (R0) ----
#define R0_FIXED              -1.0f  // >0 to use a value measured in clean air
#define BASELINE_ALPHA        0.001f
#define BASELINE_CLEAN_LIMIT  1.15f

// ---- Thresholds on response S = R0/Rs. Set from your own calibration. ----
#define WARN_ON    1.5f
#define WARN_OFF   1.3f
#define ALARM_ON   3.0f
#define ALARM_OFF  2.5f

// ---- Optional ppm estimate C = a * S^b from your calibration (0 = off) ----
#define CAL_A  0.0f
#define CAL_B  0.0f
