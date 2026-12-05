// alarm_logic.h
// Hardware-independent logic for a low-cost metal oxide (MOS) gas alarm.
// No Arduino dependencies, so it can be unit tested on a computer.
//
// Licence: MIT. Not a certified safety device.

#pragma once
#include <stdint.h>
#include <math.h>

namespace gasalarm {

// ---------------------------------------------------------------------------
// Sensor resistance from an ADC reading.
// Typical MOS module: sensor (Rs) in series with a load resistor (RL),
// output voltage taken across RL:  Vout = Vc * RL / (Rs + RL)
//   =>  Rs = RL * (Vc - Vout) / Vout
// Returns a negative value if the reading is invalid (0 V or >= Vc).
// ---------------------------------------------------------------------------
inline float sensorResistance(float vout, float vc, float rLoad) {
  if (vout <= 0.001f || vout >= vc) return -1.0f;
  return rLoad * (vc - vout) / vout;
}

// Response for an n-type sensor in a reducing gas: S = Ra / Rg (= R0 / Rs).
// S = 1 in clean air and rises as gas concentration rises.
inline float response(float rs, float r0) {
  if (rs <= 0.0f || r0 <= 0.0f) return -1.0f;
  return r0 / rs;
}

// Optional: convert response to an approximate concentration with a
// power law  C = a * S^b  (MOS sensors follow a power law; Yamazoe & Shimanoe 2008).
// a and b MUST come from your own calibration against a reference meter
// or from the datasheet of your exact sensor. Defaults are deliberately 0
// so that no made-up ppm values are reported.
struct PowerLawCal {
  float a = 0.0f;
  float b = 0.0f;
  bool valid() const { return a > 0.0f && b != 0.0f; }
};

inline float estimatePpm(float s, const PowerLawCal& cal) {
  if (!cal.valid() || s <= 0.0f) return -1.0f;
  return cal.a * powf(s, cal.b);
}

// ---------------------------------------------------------------------------
// Simple humidity correction (optional, needs a humidity sensor).
// Water vapour lowers Rs in n-type oxides, which looks like gas.
// Correction: divide the response by (1 + k * (RH - RHref)/100).
// k must be measured for your sensor; k = 0 disables the correction.
// ---------------------------------------------------------------------------
inline float humidityCorrect(float s, float rh, float rhRef, float k) {
  if (s <= 0.0f || k == 0.0f || rh < 0.0f) return s;
  float f = 1.0f + k * (rh - rhRef) / 100.0f;
  if (f < 0.2f) f = 0.2f;
  return s / f;
}

// ---------------------------------------------------------------------------
// Slow baseline tracker for drift.
// Updates R0 only when the air is judged clean (response below a limit),
// using a very slow exponential average, so a real leak does not get
// "learned" as the new baseline.
// ---------------------------------------------------------------------------
class Baseline {
 public:
  Baseline(float alpha = 0.001f, float cleanLimit = 1.15f)
      : alpha_(alpha), cleanLimit_(cleanLimit) {}

  void set(float r0) { r0_ = r0; }
  float r0() const { return r0_; }
  bool ready() const { return r0_ > 0.0f; }

  // Call once per sample with the current Rs.
  void update(float rs) {
    if (rs <= 0.0f) return;
    if (!ready()) { r0_ = rs; return; }
    float s = r0_ / rs;
    if (s < cleanLimit_) r0_ = (1.0f - alpha_) * r0_ + alpha_ * rs;
  }

 private:
  float alpha_;
  float cleanLimit_;
  float r0_ = -1.0f;
};

// ---------------------------------------------------------------------------
// Alarm state machine with hysteresis and debounce.
//   - WARMUP: heater still stabilising, never alarms
//   - NORMAL
//   - WARNING: response above warnOn for `confirmSamples` samples in a row
//   - ALARM:   response above alarmOn for `confirmSamples` samples in a row
// Clears only when response falls below the lower "off" threshold for
// `clearSamples` samples in a row. A sensor fault (invalid reading for
// `faultSamples` samples in a row) gives FAULT, which must also be signalled.
// ---------------------------------------------------------------------------
enum class State : uint8_t { WARMUP, NORMAL, WARNING, ALARM, FAULT };

inline const char* stateName(State s) {
  switch (s) {
    case State::WARMUP: return "WARMUP";
    case State::NORMAL: return "NORMAL";
    case State::WARNING: return "WARNING";
    case State::ALARM: return "ALARM";
    case State::FAULT: return "FAULT";
  }
  return "?";
}

struct Thresholds {
  float warnOn = 1.5f;    // response values; set from your own calibration
  float warnOff = 1.3f;
  float alarmOn = 3.0f;
  float alarmOff = 2.5f;
  uint16_t confirmSamples = 3;
  uint16_t clearSamples = 10;
  uint16_t faultSamples = 5;
  uint32_t warmupSamples = 180;  // e.g. 3 min at 1 sample/s
};

class AlarmFsm {
 public:
  explicit AlarmFsm(const Thresholds& t = Thresholds()) : t_(t) {}

  State state() const { return state_; }

  // Feed one response value per sample. Pass a negative value for an
  // invalid reading. Returns true if the state changed.
  bool step(float s) {
    State old = state_;

    if (s < 0.0f) {
      if (++badCount_ >= t_.faultSamples) state_ = State::FAULT;
      return state_ != old;
    }
    badCount_ = 0;
    ++samples_;  // only valid readings count toward warm-up
    if (state_ == State::FAULT)
      state_ = (samples_ < t_.warmupSamples) ? State::WARMUP : State::NORMAL;

    if (state_ == State::WARMUP) {
      if (samples_ >= t_.warmupSamples) state_ = State::NORMAL;
      return state_ != old;
    }

    // Escalation
    aboveAlarm_ = (s >= t_.alarmOn) ? aboveAlarm_ + 1 : 0;
    aboveWarn_ = (s >= t_.warnOn) ? aboveWarn_ + 1 : 0;

    if (aboveAlarm_ >= t_.confirmSamples) {
      state_ = State::ALARM;
    } else if (state_ == State::NORMAL && aboveWarn_ >= t_.confirmSamples) {
      state_ = State::WARNING;
    }

    // De-escalation
    if (state_ == State::ALARM) {
      belowOff_ = (s < t_.alarmOff) ? belowOff_ + 1 : 0;
      if (belowOff_ >= t_.clearSamples) {
        state_ = (s >= t_.warnOff) ? State::WARNING : State::NORMAL;
        belowOff_ = 0;
      }
    } else if (state_ == State::WARNING) {
      belowOff_ = (s < t_.warnOff) ? belowOff_ + 1 : 0;
      if (belowOff_ >= t_.clearSamples) { state_ = State::NORMAL; belowOff_ = 0; }
    } else {
      belowOff_ = 0;
    }
    return state_ != old;
  }

 private:
  Thresholds t_;
  State state_ = State::WARMUP;
  uint32_t samples_ = 0;
  uint16_t aboveWarn_ = 0, aboveAlarm_ = 0, belowOff_ = 0, badCount_ = 0;
};

}  // namespace gasalarm
