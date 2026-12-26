// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "../firmware/generator_monitor/generator_logic.h"

using namespace generator;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static const Limits limits = {12200, 13000, 15500, 950, 10 * kMinute};

// Looks every 30 seconds.
struct Shaker {
  Engine e;
  uint32_t now;
  explicit Shaker(uint32_t start = 0) : now(start) {}
  void looks(float mg, int n) {
    for (int i = 0; i < n; i++) {
      e.look(mg, now, 35);
      now += 30000;
    }
  }
};
struct Bench {
  Watch w;
  uint32_t now;
  explicit Bench(uint32_t start = 0) : now(start) {}
  void hold(int32_t mv, bool running, int minutes, int16_t tenths = 300) {
    for (int i = 0; i < minutes; i++) {
      w.voltage(mv, running, now, limits);
      w.temperature(tenths, now, limits);
      now += kMinute;
    }
  }
};

int main() {
  CHECK(runningAbove(1) == 300 && runningAbove(7) == 35 && runningAbove(99) == 10 && runningAbove(-3) == 300);

  for (const uint32_t start : {0u, 0xFFFFFFFFu - 20 * kMinute}) {  // also when millis() starts again
    Shaker s(start);
    s.looks(2, 1);
    CHECK(!s.e.known());
    s.looks(2, 1);
    CHECK(s.e.known() && !s.e.running());
    s.looks(400, 1);  // a door is slammed
    s.looks(2, 5);
    CHECK(!s.e.running() && s.e.totalS() == 0);
    s.looks(80, 121);  // an hour, seen from its first look to its last
    CHECK(s.e.running() && s.e.runS() == 3600 && s.e.totalS() == 3600);
    s.looks(25, 10);  // a little less than the limit, as at idle, is no stop
    CHECK(s.e.running());
    s.looks(10, 1);
    s.looks(60, 1);
    CHECK(s.e.running());
    s.looks(3, 2);
    CHECK(!s.e.running() && s.e.tenthHours(1250) == 12510 + static_cast<int32_t>(s.e.totalS() - 3600) / 360);
    const uint32_t total = s.e.totalS();
    s.looks(3, 100);
    CHECK(s.e.totalS() == total && s.e.runS() == total);
    s.looks(80, 11);
    CHECK(s.e.runS() == 300 && s.e.totalS() == total + 300);
  }
  {  // The chip stops answering: not "stopped", but not known. Time without looks is not counted
    Shaker s;
    s.looks(80, 11);
    s.looks(-1, 2);
    CHECK(s.e.running() && !s.e.fault());
    s.looks(-1, 1);
    CHECK(!s.e.known() && s.e.fault());
    const uint32_t total = s.e.totalS();
    s.looks(-1, 100);
    CHECK(s.e.totalS() == total);
    s.looks(80, 2);
    CHECK(s.e.running() && !s.e.fault() && s.e.totalS() == total + 30);
    s.now += kHour;  // the battery was empty for an hour
    s.looks(80, 1);
    CHECK(s.e.totalS() == total + 30);
  }
  {  // Hours go on after a restart, and never below nothing
    Engine e;
    e.restore(36000, 1800);
    CHECK(e.tenthHours(0) == 100 && e.tenthHours(-50) == 0 && e.tenthHours(1000) == 10100 && e.runS() == 1800);
    CHECK(e.tenthHours(1000000) == 10000100);
  }

  // 12 V over 100 k + 15 k + 100 k leaves 837 mV at the pin
  CHECK(atBattery(837, 200000, 15000, 1000) == 11997 && atBattery(837, 200000, 15000, 1010) == 12117);
  CHECK(atBattery(3000, 200000, 15000, 1000) == 43000);

  for (const uint32_t start : {0u, 0xFFFFFFFFu - 5 * kMinute}) {  // low at rest
    Bench b(start);
    b.hold(12700, false, 60);
    CHECK(!b.w.alarm() && !b.w.fault());
    b.hold(12100, false, 10);
    CHECK(!b.w.low());
    b.hold(12100, false, 1);
    CHECK(b.w.low() && !b.w.uncharged());
    b.hold(12300, false, 3);
    CHECK(b.w.low());
    b.hold(13800, true, 1);
    CHECK(!b.w.alarm());
  }
  {  // The alternator does not charge. It is still said after the engine has stopped
    Bench b;
    b.hold(12600, false, 30);
    b.hold(12500, true, 10);
    CHECK(!b.w.uncharged());
    b.hold(12500, true, 1);
    CHECK(b.w.uncharged());
    b.hold(12600, false, 100);
    CHECK(b.w.uncharged() && !b.w.low());
    b.hold(13900, true, 1);
    CHECK(!b.w.alarm());
  }
  {  // Short test runs don't add up to a warning
    Bench b;
    for (int i = 0; i < 5; i++) {
      b.hold(12500, true, 6);
      b.hold(12600, false, 6);
    }
    CHECK(!b.w.alarm());
  }
  {  // 24 V set, and its charger running away
    Bench b;
    b.hold(25400, false, 5);
    CHECK(b.w.per12V() == 12700);
    b.hold(24000, false, 11);
    CHECK(b.w.low());
    b.hold(17000, false, 5);
    CHECK(b.w.low() && b.w.per12V() == 8500);
    b.hold(28000, true, 5);
    CHECK(!b.w.alarm());
    b.hold(34000, true, 11);
    CHECK(b.w.overcharged() && !b.w.fault());
  }
  {  // Hot: two readings in a row, and over 5 degrees below
    Bench b;
    b.hold(13800, true, 1, 960);
    CHECK(!b.w.hot());
    b.hold(13800, true, 1, 960);
    CHECK(b.w.hot());
    b.hold(13800, true, 1, 910);
    CHECK(b.w.hot());
    for (int i = 0; i < 3; i++) b.w.noTemperature();
    CHECK(b.w.hot() && b.w.fault() && !b.w.temperatureKnown());  // a melted probe is no all-clear
    b.hold(13800, true, 1, 890);
    CHECK(!b.w.hot() && !b.w.fault());
  }
  for (const int32_t mv : {0, 4000, 34000, 41000}) {  // blown fuse, swapped leads, larger set, uncut D0 pin
    Bench b;
    b.hold(12000, false, 12);
    CHECK(b.w.low());
    b.hold(mv, false, 2);
    CHECK(!b.w.voltageKnown() && !b.w.fault());
    b.hold(mv, false, 1);
    CHECK(b.w.fault() && !b.w.low());
    b.hold(12700, false, 1);
    CHECK(!b.w.fault() && b.w.voltageKnown());
  }

  CHECK(tenths(0x0191) == 251 && tenths(static_cast<int16_t>(0xFF5E)) == -101);  // from its data sheet
  CHECK(!believable(kPowerUpRaw, kProbeConfig, false, 0) && !believable(kPowerUpRaw, kProbeConfig, true, 300));
  CHECK(believable(kPowerUpRaw, kProbeConfig, true, 840) && !believable(400, 0x7F, true, 250) && believable(400, kProbeConfig, false, 0));

  std::printf(failures ? "%d checks failed\n" : "Logic: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
