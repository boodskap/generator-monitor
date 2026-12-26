// Runs the sketch itself against a pretend generator, battery and probe. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>

#include "generator_monitor.ino"

uint32_t fakeMs = 0;
int fakePinCounts = 0, fakeWrites = 0;
uint16_t fakeBatteryMv = 4000;
float fakeShakeMg = 2;
bool fakeProbePower = false;
uint8_t fakeFile[64];
size_t fakeFileSize = 0;
sensorlink::Items<sensorlink::kMaxSettings> fakeChanged;
std::vector<FakeProbe> fakeProbes;
void digitalWrite(uint8_t pin, uint8_t level) { if (pin == PIN_PROBE_ON) fakeProbePower = level == HIGH; }

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

// What the chip reads on D0. pinCut: whether the radio board's 10 k to 3V3 is out of the way.
static void wire(double batteryVolts, bool leadsOn = true, bool pinCut = true) {
  double conductance = 1 / 15000.0, current = 0;
  if (leadsOn) {
    conductance += 1 / 200000.0;
    current += batteryVolts / 200000.0;
  }
  const double source = 1 / conductance + 22000;  // the divider, then 22 k in front of the pin
  double volts = current / conductance;
  if (!pinCut) volts += (3.3 - volts) * source / (source + 10000);
  if (volts < 0) volts = 0;
  if (volts > 3) volts = 3;
  fakePinCounts = static_cast<int>(volts / 3 * 4096);
  if (fakePinCounts > 4095) fakePinCounts = 4095;
}
static void probe(float celsius) {
  FakeProbe p;
  const uint8_t a[8] = {0x28, 1, 1, 2, 3, 4, 5, 0};
  memcpy(p.address, a, 8);
  p.raw = static_cast<int16_t>(celsius * 16);
  fakeProbes = {p};
}

static int earlyReports = 0;
static float caseC = 30;
static sensorlink::Report round(bool delivered = true) {
  sensorlink::Report r;
  r.batteryMv = fakeBatteryMv;
  measure(r, caseC);
  CHECK(!fakeProbePower);  // the probe never stays on
  reported(delivered);
  return r;
}
// Sleeps as sensor_node.h does. The report of an early wake is sent at once.
static void sleepMinutes(uint32_t minutes) {
  const uint32_t start = millis();
  while (millis() - start < minutes * 60000) {
    if (reportNow()) {
      earlyReports++;
      round();
    }
    delay(2000);
  }
}
static bool near(int32_t value, int32_t wanted, int32_t by) { return value >= wanted - by && value <= wanted + by; }

int main() {
  using namespace sensorlink;
  wire(12.7);
  probe(31.5f);
  setup();
  Report r = round();
  CHECK(r.values.list[0].code == kRunning && r.values.list[0].value == 0);
  CHECK(near(r.values.get(kVoltage, 0), 12700, 40));
  CHECK(r.values.get(kTemperature, 0) == 315 && r.values.get(kRunHours, 9) == 0);
  CHECK(r.values.get(kAlarm, 9) == 0 && r.values.get(kSensorFault, 9) == 0 && r.values.get(kServiceDue, 9) == 0);
  CHECK(r.values.count <= kMaxValues);
  int temperatures = 0;
  for (size_t i = 0; i < r.values.count; i++) temperatures += r.values.list[i].code == kTemperature;
  CHECK(temperatures == 2);
  sleepMinutes(120);
  CHECK(earlyReports == 0 && fakeWrites == 0);

  // It starts: told within a minute or so, and once. Two hours later it stops
  fakeShakeMg = 90;
  wire(13.9);
  sleepMinutes(2);
  CHECK(earlyReports == 1 && round().values.get(kRunning, 0) == 1);
  sleepMinutes(118);
  CHECK(earlyReports == 1 && fakeWrites >= 3 && fakeWrites <= 4);
  r = round();
  CHECK(near(r.values.get(kRunTime, 0), 119, 1) && near(r.values.get(kRunHours, 0), 20, 1));
  fakeShakeMg = 2;
  wire(12.8);
  sleepMinutes(5);
  CHECK(earlyReports == 2);
  r = round();
  CHECK(r.values.get(kRunning, 9) == 0 && near(r.values.get(kRunTime, 0), 120, 1));

  // The hours survive a restart, also a damaged file does no harm
  beforeRestart();
  const uint32_t total = engine.totalS();
  engine = generator::Engine();
  loaded = false;
  loadRun();
  CHECK(engine.totalS() == total && total > 7000);
  fakeFile[1] ^= 0x10;
  engine = generator::Engine();
  loaded = false;
  loadRun();
  CHECK(engine.totalS() == 0);
  engine.restore(total, 60);
  sleepMinutes(2);

  // Service: at 250 hours on the generator's own counter
  fakeChanged.add(kOffset, 247);
  CHECK(near(round().values.get(kRunHours, 0), 2490, 1));
  earlyReports = 0;
  fakeShakeMg = 90;
  wire(13.9);
  sleepMinutes(70);
  CHECK(earlyReports == 2 && round().values.get(kServiceDue, 0) == 1);  // the start, and the service
  fakeChanged.add(kServiceHours, 500);
  sleepMinutes(2);
  CHECK(round().values.get(kServiceDue, 9) == 0);

  // It runs, and nothing charges the battery
  wire(12.5);
  sleepMinutes(13);
  CHECK(round().values.get(kAlarm, 0) == 1);
  wire(13.9);
  sleepMinutes(2);
  CHECK(round().values.get(kAlarm, 9) == 0);
  // The engine gets hot, and passes 85 degrees on its way without a fault
  for (float c = 60; c <= 97; c += 1) {
    probe(c);
    sleepMinutes(1);
    CHECK(!watch.fault() && watch.temperatureKnown());
  }
  sleepMinutes(2);
  CHECK(round().values.get(kAlarm, 0) == 1);
  probe(40);
  sleepMinutes(2);
  fakeShakeMg = 2;
  wire(12.7);
  sleepMinutes(2);

  // Everything that is wrong with the wiring has to end as a fault, with no voltage
  const struct { double volts; bool leads, cut; } wrong[] = {
      {12.7, false, true},   // a fuse is blown or a lead is off
      {-12.7, true, true},   // the leads are swapped
      {52, true, true},      // a 48 V battery
      {12.0, true, false},   // the D0 pin was not cut
      {14.0, true, false},
      {24.0, true, false},
      {12.0, false, false},
  };
  for (const auto& w : wrong) {
    wire(12.7);
    sleepMinutes(4);
    CHECK(round().values.get(kSensorFault, 9) == 0);
    wire(w.volts, w.leads, w.cut);
    earlyReports = 0;
    sleepMinutes(5);
    r = round();
    CHECK(earlyReports == 1);
    CHECK(r.values.get(kSensorFault, 0) == 1 && !r.values.find(kVoltage));
  }
  // The same at the very first start
  watch = generator::Watch();
  sampledOnce = false;
  CHECK(round().values.get(kSensorFault, 0) == 1);
  wire(12.7);
  sleepMinutes(2);

  // No probe: no temperature at all, or the case's would be taken for the engine's
  fakeProbes.clear();
  sleepMinutes(5);
  r = round();
  CHECK(!r.values.find(kTemperature) && r.values.find(kVoltage) && r.values.get(kSensorFault, 0) == 1);
  probe(30);
  sleepMinutes(2);
  // No accelerometer, as on a XIAO that is not the Sense: a fault, and nothing said about running
  fakeShakeMg = -1;
  sleepMinutes(3);
  r = round();
  CHECK(!r.values.find(kRunning) && !r.values.find(kRunTime) && r.values.get(kSensorFault, 0) == 1);
  fakeShakeMg = 2;
  sleepMinutes(3);
  CHECK(round().values.get(kSensorFault, 9) == 0);

  // Its own case gets too hot for the lithium cell
  caseC = 61;
  CHECK(round().values.get(kAlarm, 0) == 1);
  caseC = 57;
  CHECK(round().values.get(kAlarm, 0) == 1);
  caseC = 40;
  CHECK(round().values.get(kAlarm, 9) == 0);

  // A report that did not arrive is tried again
  fakeShakeMg = 90;
  delay(30000);
  reportNow();
  delay(30000);
  CHECK(reportNow());
  round(false);
  delay(30000);
  CHECK(reportNow());
  round(true);
  delay(30000);
  CHECK(!reportNow());

  // The monitor's own cell is empty: it is left alone
  fakeBatteryMv = 3200;
  earlyReports = 0;
  fakeShakeMg = 2;
  const uint32_t before = sampledAt;
  sleepMinutes(60);
  CHECK(earlyReports == 0 && sampledAt == before);

  std::printf(failures ? "%d checks failed\n" : "Sketch: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
