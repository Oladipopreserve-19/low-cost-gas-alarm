// Host unit tests for alarm_logic.h
// Build and run:  g++ -std=c++17 -I../firmware/gas_alarm test_alarm_logic.cpp -o t && ./t
#include <cstdio>
#include <cmath>
#include "alarm_logic.h"
using namespace gasalarm;

static int fails = 0, passes = 0;
#define CHECK(c) do { if (c) passes++; else { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static bool near(float a, float b, float tol = 1e-3f) { return fabsf(a - b) <= tol * fmaxf(1.0f, fabsf(b)); }

static Thresholds quick() { Thresholds t; t.warmupSamples = 5; return t; }
static void feed(AlarmFsm& f, float s, int n) { for (int i = 0; i < n; i++) f.step(s); }

int main() {
  // --- sensorResistance ---
  CHECK(near(sensorResistance(2.5f, 5.0f, 10000.0f), 10000.0f));  // Vout = Vc/2 -> Rs = RL
  CHECK(near(sensorResistance(1.0f, 5.0f, 10000.0f), 40000.0f));
  CHECK(sensorResistance(0.0f, 5.0f, 10000.0f) < 0);              // open circuit
  CHECK(sensorResistance(5.0f, 5.0f, 10000.0f) < 0);              // short / saturated

  // --- response ---
  CHECK(near(response(10000, 10000), 1.0f));
  CHECK(near(response(2500, 10000), 4.0f));
  CHECK(response(-1, 10000) < 0);

  // --- ppm estimate is off unless calibrated ---
  PowerLawCal cal;
  CHECK(estimatePpm(3.0f, cal) < 0);
  cal.a = 10.0f; cal.b = 2.0f;
  CHECK(near(estimatePpm(3.0f, cal), 90.0f));

  // --- humidity correction ---
  CHECK(near(humidityCorrect(2.0f, 80, 50, 0.0f), 2.0f));         // disabled
  CHECK(humidityCorrect(2.0f, 80, 50, 0.5f) < 2.0f);              // humid air lowers S
  CHECK(near(humidityCorrect(2.0f, 50, 50, 0.5f), 2.0f));         // at reference RH

  // --- baseline tracks slow drift in clean air ---
  Baseline b(0.1f, 1.15f);
  b.update(10000); CHECK(near(b.r0(), 10000));
  for (int i = 0; i < 200; i++) b.update(10500);                  // slow drift
  CHECK(near(b.r0(), 10500, 0.01f));
  // --- but does not learn a gas leak ---
  float before = b.r0();
  for (int i = 0; i < 500; i++) b.update(3000);                   // S = 3.5
  CHECK(near(b.r0(), before));

  // --- FSM: warm-up never alarms ---
  AlarmFsm f(quick());
  f.step(10.0f); f.step(10.0f);
  CHECK(f.state() == State::WARMUP);
  feed(f, 1.0f, 5);
  CHECK(f.state() == State::NORMAL);

  // --- a single spike is ignored (debounce) ---
  f.step(5.0f); f.step(1.0f);
  CHECK(f.state() == State::NORMAL);

  // --- warning, then alarm ---
  feed(f, 1.8f, 3);  CHECK(f.state() == State::WARNING);
  feed(f, 3.5f, 3);  CHECK(f.state() == State::ALARM);

  // --- hysteresis: value between alarmOff and alarmOn keeps ALARM ---
  feed(f, 2.7f, 50); CHECK(f.state() == State::ALARM);

  // --- clears to WARNING, then NORMAL ---
  feed(f, 1.4f, 10); CHECK(f.state() == State::WARNING);
  feed(f, 1.0f, 10); CHECK(f.state() == State::NORMAL);

  // --- direct jump NORMAL -> ALARM on a big leak ---
  feed(f, 6.0f, 3);  CHECK(f.state() == State::ALARM);
  feed(f, 1.0f, 10); CHECK(f.state() == State::NORMAL);

  // --- sensor fault and recovery ---
  feed(f, -1.0f, 4); CHECK(f.state() == State::NORMAL);
  f.step(-1.0f);     CHECK(f.state() == State::FAULT);
  f.step(1.0f);      CHECK(f.state() == State::NORMAL);

  // --- fault during warm-up returns to warm-up, not NORMAL ---
  AlarmFsm g(quick());
  feed(g, -1.0f, 5); CHECK(g.state() == State::FAULT);
  g.step(1.0f);      CHECK(g.state() == State::WARMUP);

  printf("%d passed, %d failed\n", passes, fails);
  return fails ? 1 : 0;
}
