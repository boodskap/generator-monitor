// What the generator monitor decides: whether the engine runs and for how long, whether the readings
// of the starter battery and the engine make sense, and when to warn. It uses no Arduino code, so it
// can also be tested on a computer. Times are millis(), and only differences are used, so it does not
// matter that they start again after 49 days.
#pragma once
#include <stdint.h>

namespace generator {

constexpr uint32_t kMinute = 60000;
constexpr uint32_t kHour = 60 * kMinute;

// ---------- Shaking: does the engine run? ----------

// Shaking that counts as running, in thousandths of g, for a sensitivity of 1 to 10.
inline float runningAbove(int32_t sensitivity) {
  static const uint16_t limits[10] = {300, 200, 140, 100, 70, 50, 35, 25, 15, 10};
  return limits[sensitivity < 1 ? 0 : sensitivity > 10 ? 9 : sensitivity - 1];
}

constexpr uint8_t kLooksNeeded = 2;     // looks in a row that agree, so that a slammed door is no start
constexpr uint8_t kFailuresNeeded = 3;  // failures in a row before it is a fault
constexpr float kStopShare = 0.6f;      // it only counts as stopped well below the limit
constexpr uint32_t kLongestGap = 5 * kMinute;  // looks further apart than this prove nothing in between

class Engine {
 public:
  // Goes on from what was kept through a restart.
  void restore(uint32_t totalS, uint32_t lastRunS) {
    totalS_ = totalS;
    runS_ = lastRunS;
  }

  // One look at the shaking, or a negative number if the chip did not answer.
  void look(float mg, uint32_t now, float limitMg) {
    if (mg < 0) {
      if (failures_ < kFailuresNeeded) failures_++;
      if (failures_ < kFailuresNeeded) return;
      known_ = running_ = false;
      agreeing_ = 0;
      return;
    }
    failures_ = 0;
    if (running_) add(now);
    const bool shakes = mg >= (running_ ? limitMg * kStopShare : limitMg);
    if (known_ && shakes == running_) {
      agreeing_ = 0;
      return;
    }
    if (agreeing_ == 0) changeAt_ = now;
    if (++agreeing_ < kLooksNeeded) return;
    agreeing_ = 0;
    known_ = true;
    running_ = shakes;
    if (running_) {  // it has been running since the first of these looks
      runS_ = 0;
      restMs_ = 0;
      countedTo_ = changeAt_;
      add(now);
    }
  }

  bool known() const { return known_; }
  bool running() const { return running_; }
  bool fault() const { return failures_ >= kFailuresNeeded; }
  uint32_t totalS() const { return totalS_; }
  uint32_t runS() const { return runS_; }  // of this run, or of the last one
  // Hours in tenths, as on the generator's own counter. startHours was on it when the count was 0.
  int32_t tenthHours(int32_t startHours) const {
    const int64_t tenths = static_cast<int64_t>(startHours) * 10 + totalS_ / 360;
    return tenths < 0 ? 0 : tenths > INT32_MAX ? INT32_MAX : static_cast<int32_t>(tenths);
  }

 private:
  void add(uint32_t now) {
    const uint32_t passed = now - countedTo_;
    countedTo_ = now;
    if (passed > kLongestGap) return;
    restMs_ += passed;
    totalS_ += restMs_ / 1000;
    runS_ += restMs_ / 1000;
    restMs_ %= 1000;
  }

  bool known_ = false, running_ = false;
  uint8_t agreeing_ = 0, failures_ = 0;
  uint32_t changeAt_ = 0, countedTo_ = 0, restMs_ = 0, totalS_ = 0, runS_ = 0;
};

// ---------- The starter battery and the engine's warmth ----------

constexpr int32_t kLeastMv = 5000;      // below this there is no battery on the leads, or they are swapped
constexpr int32_t kMostMv = 33000;      // above this it is no 12 or 24 V set, or the D0 pin was not cut
constexpr int32_t kPairAboveMv = 18000;  // a 24 V set. A 12 V one never gets here
constexpr int32_t kMostPairMv = 40000;  // a known 24 V set with a runaway charger. The input reads to 43 V
constexpr int32_t kBackByMv = 200;      // a warning about the voltage ends only this far inside its limit
constexpr int16_t kBackByTenths = 50;   // and one about the engine 5 degrees inside
constexpr uint32_t kHotTime = kMinute;  // hot in two readings in a row
constexpr uint32_t kOverchargeTime = 10 * kMinute;

// Volts at the battery from volts at the pin. scale is in thousandths.
inline int32_t atBattery(int32_t pinMv, uint32_t leadsOhm, uint32_t inputOhm, int32_t scale) {
  const int64_t mv = static_cast<int64_t>(pinMv) * (leadsOhm + inputOhm) / inputOhm;
  return static_cast<int32_t>((mv * scale + 500) / 1000);
}

// True once something has been so for long enough. It ends as soon as `over` says so.
class Lasting {
 public:
  bool update(bool begins, bool over, uint32_t now, uint32_t delayMs) {
    if (!going_ && begins) {
      going_ = true;
      since_ = now;
    } else if (going_ && over) {
      going_ = on_ = false;
    }
    if (going_ && now - since_ >= delayMs) on_ = true;  // stays on when millis() starts again
    return on_;
  }
  void clear() { going_ = on_ = false; }
  bool on() const { return on_; }

 private:
  bool going_ = false, on_ = false;
  uint32_t since_ = 0;
};

struct Limits {
  int32_t lowMv, chargingMv, overchargeMv;  // for a 12 V battery. chargingMv 0: never warn
  int16_t hotTenths;
  uint32_t delayMs;
};

class Watch {
 public:
  void voltage(int32_t mv, bool running, uint32_t now, const Limits& l) {
    if (mv < kLeastMv || mv > (pair_ ? kMostPairMv : kMostMv)) {
      if (badVoltage_ < kFailuresNeeded) badVoltage_++;
      if (badVoltage_ < kFailuresNeeded) return;
      // Nothing is known about the battery any more. The fault itself is the warning.
      known_ = pair_ = false;
      low_.clear();
      uncharged_.clear();
      overcharged_.clear();
      return;
    }
    badVoltage_ = 0;
    known_ = true;
    mv_ = mv;
    if (mv > kPairAboveMv) pair_ = true;  // it stays one when it runs flat
    const int32_t one = per12V();
    low_.update(!running && one < l.lowMv, one >= l.lowMv + kBackByMv, now, l.delayMs);
    // The engine runs and the voltage does not rise: a broken belt, or the alternator. This stays on
    // after the engine has stopped, until the battery is seen being charged.
    const bool missing = running && one < l.chargingMv;
    if (!running && !uncharged_.on()) uncharged_.clear();
    uncharged_.update(missing, one >= l.chargingMv + kBackByMv || l.chargingMv == 0, now, l.delayMs);
    overcharged_.update(one > l.overchargeMv, one <= l.overchargeMv - kBackByMv, now, kOverchargeTime);
  }

  void temperature(int16_t tenths, uint32_t now, const Limits& l) {
    probeSeen_ = true;
    badProbe_ = 0;
    tenths_ = tenths;
    hot_.update(tenths > l.hotTenths, tenths <= l.hotTenths - kBackByTenths, now, kHotTime);
  }
  // Call this instead when the probe did not answer. A warning stays on: a probe that breaks in the
  // heat is no all-clear.
  void noTemperature() {
    if (badProbe_ < kFailuresNeeded) badProbe_++;
  }

  bool voltageKnown() const { return known_ && badVoltage_ == 0; }
  bool temperatureKnown() const { return probeSeen_ && badProbe_ == 0; }
  int32_t mv() const { return mv_; }
  int16_t tenths() const { return tenths_; }
  int32_t per12V() const { return pair_ ? mv_ / 2 : mv_; }

  bool low() const { return low_.on(); }
  bool uncharged() const { return uncharged_.on(); }
  bool overcharged() const { return overcharged_.on(); }
  bool hot() const { return hot_.on(); }
  bool alarm() const { return low() || uncharged() || overcharged() || hot(); }
  // A missing probe counts too: the monitor is meant to have one.
  bool fault() const { return badVoltage_ >= kFailuresNeeded || badProbe_ >= kFailuresNeeded; }

 private:
  Lasting low_, uncharged_, overcharged_, hot_;
  bool known_ = false, pair_ = false, probeSeen_ = false;
  uint8_t badVoltage_ = 0, badProbe_ = 0;
  int32_t mv_ = 0;
  int16_t tenths_ = 0;
};

// ---------- The temperature probe (DS18B20) ----------

constexpr uint8_t kProbeConfig = 0x5F;     // 11 bits, steps of 0.125 °C, as the sketch sets it
constexpr int16_t kPowerUpRaw = 0x0550;    // 85 °C: what it holds before its first measurement

// Whether an answer can be believed. A real engine passes 85 °C, so that number only counts when the
// reading before it was close by. raw is in sixteenths of a degree, before in tenths.
inline bool believable(int16_t raw, uint8_t config, bool knownBefore, int16_t before) {
  if (config != kProbeConfig || raw < -55 * 16 || raw > 125 * 16) return false;
  return raw != kPowerUpRaw || (knownBefore && before >= 750 && before <= 950);
}

// Sixteenths of a degree to tenths, rounded.
inline int16_t tenths(int16_t raw) {
  const int32_t scaled = static_cast<int32_t>(raw) * 10;
  return static_cast<int16_t>((scaled + (scaled < 0 ? -8 : 8)) / 16);
}

}  // namespace generator
