// gas_alarm.ino
// Open-source household gas alarm for ESP32 + a metal oxide (MOS) gas sensor.
// The local buzzer works without Wi-Fi. Phone alerts are sent through ntfy
// (open-source push notification service) when Wi-Fi is available.
//
// Licence: MIT. THIS IS A RESEARCH PROTOTYPE, NOT A CERTIFIED SAFETY DEVICE.
// Do not rely on it as your only protection against CO or gas leaks.

#include <WiFi.h>
#include <HTTPClient.h>
#include "alarm_logic.h"
#include "config.h"

using namespace gasalarm;

Baseline baseline(BASELINE_ALPHA, BASELINE_CLEAN_LIMIT);
Thresholds thr;
AlarmFsm* fsm;
PowerLawCal cal;

uint32_t lastSample = 0, lastWifiTry = 0, lastHeartbeat = 0;
bool silenced = false;
uint32_t silenceUntil = 0;

// --------------------------------------------------------------------------
float readVout() {
  // Average several readings to reduce noise. analogReadMilliVolts uses the
  // ESP32 factory ADC calibration.
  uint32_t sum = 0;
  for (int i = 0; i < ADC_AVG; i++) sum += analogReadMilliVolts(PIN_SENSOR);
  float vAdc = (sum / (float)ADC_AVG) / 1000.0f;
  if (vAdc > ADC_MAX_V) return -1.0f;  // ADC saturated: treat as invalid, not as clean air
  return vAdc * DIVIDER_RATIO;  // undo the resistor divider in front of the ADC
}

void connectWifi() {
  if (strlen(WIFI_SSID) == 0 || WiFi.status() == WL_CONNECTED) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
}

void notify(const char* title, const String& msg, const char* priority) {
  Serial.printf("[notify] %s: %s\n", title, msg.c_str());
  if (strlen(NTFY_TOPIC) == 0 || WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  http.begin(String(NTFY_SERVER) + "/" + NTFY_TOPIC);
  http.addHeader("Title", title);
  http.addHeader("Priority", priority);
  http.addHeader("Tags", "warning");
  int code = http.POST(msg);
  Serial.printf("[notify] HTTP %d\n", code);
  http.end();
}

void setOutputs(State s, uint32_t now) {
  bool beep = false;
  switch (s) {
    case State::ALARM:   beep = true; break;                       // continuous
    case State::WARNING: beep = (now / 500) % 4 == 0; break;       // short chirp
    case State::FAULT:   beep = (now % 30000) < 150; break;          // short chirp every 30 s
    default: beep = false;
  }
  if (silenced && now < silenceUntil && s != State::ALARM) beep = false;
  digitalWrite(PIN_BUZZER, beep ? HIGH : LOW);
  digitalWrite(PIN_LED, (s == State::NORMAL) ? LOW : HIGH);
}

// --------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  analogSetAttenuation(ADC_11db);

  thr.warnOn = WARN_ON;   thr.warnOff = WARN_OFF;
  thr.alarmOn = ALARM_ON; thr.alarmOff = ALARM_OFF;
  thr.warmupSamples = WARMUP_SECONDS * 1000UL / SAMPLE_MS;
  fsm = new AlarmFsm(thr);
  cal.a = CAL_A; cal.b = CAL_B;
  if (R0_FIXED > 0) baseline.set(R0_FIXED);

  // Self test: short beep so the user knows the buzzer works.
  digitalWrite(PIN_BUZZER, HIGH); delay(200); digitalWrite(PIN_BUZZER, LOW);
  connectWifi();
  Serial.println("ms,vout_V,rs_ohm,r0_ohm,response,ppm_est,state");
}

void loop() {
  uint32_t now = millis();

  // Button: short press silences WARNING/FAULT for 10 min (never ALARM).
  if (digitalRead(PIN_BUTTON) == LOW) { silenced = true; silenceUntil = now + 600000UL; }

  if (WiFi.status() != WL_CONNECTED && now - lastWifiTry > 30000) {
    lastWifiTry = now; connectWifi();
  }

  if (now - lastSample >= SAMPLE_MS) {
    lastSample = now;
    float vout = readVout();
    float rs = sensorResistance(vout, SENSOR_VC, R_LOAD);

    // Only learn the baseline after warm-up, so the cold sensor is not used.
    if (fsm->state() != State::WARMUP && R0_FIXED <= 0) baseline.update(rs);
    else if (!baseline.ready() && fsm->state() != State::WARMUP) baseline.set(rs);

    float s = baseline.ready() ? response(rs, baseline.r0()) : (rs > 0 ? 1.0f : -1.0f);
    float ppm = estimatePpm(s, cal);

    bool changed = fsm->step(s);
    State st = fsm->state();

    Serial.printf("%lu,%.3f,%.0f,%.0f,%.3f,%.1f,%s\n", (unsigned long)now, vout, rs,
                  baseline.r0(), s, ppm, stateName(st));

    if (changed) {
      String msg = String(DEVICE_NAME) + ": " + stateName(st) +
                   " (response " + String(s, 2) + ")";
      if (st == State::ALARM) notify("GAS ALARM", msg + ". Open windows, turn off gas and generator, leave the room.", "urgent");
      else if (st == State::WARNING) notify("Gas warning", msg, "high");
      else if (st == State::FAULT) notify("Sensor fault", msg, "default");
      else if (st == State::NORMAL) { notify("Back to normal", msg, "low"); silenced = false; }
    }
  }

  // Daily heartbeat so the owner knows the device is alive.
  if (now - lastHeartbeat > 86400000UL) {
    lastHeartbeat = now;
    notify("Heartbeat", String(DEVICE_NAME) + " is running", "min");
  }

  setOutputs(fsm->state(), now);
}
