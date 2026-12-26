// Generator monitor: Seeed XIAO nRF52840 Sense + Wio-SX1262 + a resistor divider on the starter
// battery + one DS18B20 probe on the engine. The accelerometer built into the XIAO Sense feels whether
// the engine runs, so the case has to be bolted to the generator's canopy. It only looks: nothing here
// can start or stop anything. Sleeping, radio, LoRaWAN and settings are in sensor_node.h, which every
// sensor product shares.
#include <OneWire.h>

#include "generator_logic.h"
#include "sensor_node.h"
#include "vibration.h"

constexpr uint8_t PIN_SENSE = A0;     // D0: middle of the divider. The XIAO's own D0 pin must be cut
constexpr uint8_t PIN_PROBE = D6;     // the probe's data wire, with 4.7 k to PIN_PROBE_ON
constexpr uint8_t PIN_PROBE_ON = D7;  // HIGH feeds the probe, through 47 ohm

constexpr uint32_t CONVERSION_MS = 400;  // the DS18B20 needs 375 ms for steps of 0.125 °C
constexpr uint32_t LISTEN_MS = 100;      // so that the alternator's ripple cancels
constexpr const char* RUN_FILE = "/run";

OneWire bus(PIN_PROBE);
generator::Engine engine;
generator::Watch watch;
bool loaded = false, caseHot = false;
uint32_t lookedAt = 0, sampledAt = 0, savedAt = 0, savedS = 0;
bool lookedOnce = false, sampledOnce = false, ownBatteryEmpty = false;

struct Told {
  int8_t running;  // 1, 0, or -1 when it is not known
  bool alarm, fault, service;
  bool operator==(const Told& o) const { return running == o.running && alarm == o.alarm && fault == o.fault && service == o.service; }
};
Told told = {}, measured = {};  // what the last report that arrived said, and what the newest one says
bool toldOnce = false;

// ---------- The running hours, kept when the power goes ----------

struct SavedRun {
  uint32_t totalS, runS;
  uint32_t check;  // finds damage
};

void loadRun() {
  if (loaded) return;
  loaded = true;
  SavedRun saved;
  if (readFile(RUN_FILE, &saved, sizeof(saved)) && saved.check == ~(saved.totalS ^ saved.runS)) engine.restore(saved.totalS, saved.runS);
  savedS = engine.totalS();
  savedAt = millis();
}

void saveRun() {
  if (!loaded || engine.totalS() == savedS) return;
  const SavedRun saved = {engine.totalS(), engine.runS(), ~(engine.totalS() ^ engine.runS())};
  if (writeFile(RUN_FILE, &saved, sizeof(saved))) savedS = saved.totalS;
  savedAt = millis();
}

// ---------- Looking ----------

void lookAtEngine() {
  loadRun();
  const bool ran = engine.running();
  engine.look(vibration::measure(), millis(), generator::runningAbove(setting(sensorlink::kSensitivity)));
  lookedAt = millis();
  lookedOnce = true;
  // At a stop nothing is missed, and in a long run not too often, to spare the flash.
  if ((ran && !engine.running()) || millis() - savedAt >= SAVE_EVERY_MS) saveRun();
}

int32_t readStarterBatteryMv() {
  uint64_t sum = 0;
  uint32_t count = 0;
  const uint32_t start = millis();
  while (millis() - start < LISTEN_MS) {
    sum += analogRead(PIN_SENSE);
    count++;
    delay(1);
  }
  // 3.0 V reference, 12 bits, as set in sensor_node.h
  const int32_t pinMv = static_cast<int32_t>((sum * 3000 + count * 2048ULL) / (count * 4096ULL));
  return generator::atBattery(pinMv, LEADS_OHM, INPUT_OHM, setting(sensorlink::kScale));
}

// Reads the probe. Returns false if it did not answer.
bool askProbe(int16_t& raw, uint8_t& config) {
  if (!bus.reset()) return false;
  // Two spare bytes and the resolution, and then start
  bus.skip();
  bus.write(0x4E);
  bus.write(0);
  bus.write(0);
  bus.write(generator::kProbeConfig);
  bus.reset();
  bus.skip();
  bus.write(0x44);
  delay(CONVERSION_MS);
  if (!bus.reset()) return false;
  bus.skip();
  bus.write(0xBE);
  uint8_t data[9];
  for (uint8_t& b : data) b = bus.read();
  if (OneWire::crc8(data, 8) != data[8]) return false;
  raw = static_cast<int16_t>(data[1] << 8 | data[0]);
  config = data[4];
  return true;
}

// The probe only has power while it is read, so a cut or crushed cable can't drain the battery.
bool readProbe(int16_t& tenths) {
  pinMode(PIN_PROBE_ON, OUTPUT);
  digitalWrite(PIN_PROBE_ON, HIGH);
  delay(10);
  int16_t raw = 0;
  uint8_t config = 0;
  const bool good = askProbe(raw, config) && generator::believable(raw, config, watch.temperatureKnown(), watch.tenths());
  digitalWrite(PIN_PROBE_ON, LOW);
  pinMode(PIN_PROBE, INPUT);
  if (good) tenths = generator::tenths(raw);
  return good;
}

void sample() {
  generator::Limits limits;
  limits.lowMv = setting(sensorlink::kLowMv);
  limits.chargingMv = CHARGING_MV;
  limits.overchargeMv = OVERCHARGE_MV;
  limits.hotTenths = setting(sensorlink::kHighC) * 10;
  limits.delayMs = setting(sensorlink::kAlarmDelayMin) * generator::kMinute;
  watch.voltage(readStarterBatteryMv(), engine.running(), millis(), limits);
  int16_t tenths;
  if (readProbe(tenths)) watch.temperature(tenths, millis(), limits);
  else watch.noTemperature();
  sampledAt = millis();
  sampledOnce = true;
}

int32_t hoursNow() { return engine.tenthHours(setting(sensorlink::kOffset)); }

Told stateNow() {
  Told now;
  now.running = engine.known() ? engine.running() : -1;
  now.alarm = watch.alarm() || caseHot;
  now.fault = watch.fault() || engine.fault();
  now.service = hoursNow() >= setting(sensorlink::kServiceHours) * 10;
  return now;
}

// ---------- What sensor_node.h asks for ----------

void prepareSensor() {
  digitalWrite(PIN_PROBE_ON, LOW);
  pinMode(PIN_PROBE_ON, OUTPUT);
  pinMode(PIN_PDM_PWR, OUTPUT);  // the board's microphone is never used, so it stays off
  digitalWrite(PIN_PDM_PWR, LOW);
  vibration::powerOff();
}

// Asked every two seconds while the sensor sleeps.
bool reportNow() {
  if (lookedOnce && millis() - lookedAt < LOOK_EVERY_MS) return false;
  ownBatteryEmpty = readBatteryMv() < BATTERY_STOP_MV;
  if (ownBatteryEmpty) {
    saveRun();
    lookedAt = millis();  // see again later
    lookedOnce = true;
    return false;
  }
  lookAtEngine();
  if (!sampledOnce || millis() - sampledAt >= SAMPLE_EVERY_MS) sample();
  return !toldOnce || !(stateNow() == told);
}

void measure(sensorlink::Report& report, float chipC) {
  loadRun();
  if (report.batteryMv >= BATTERY_STOP_MV) {
    // Normally reportNow() has looked a moment ago. This is for the first round, where three looks
    // show at once whether everything is there.
    if (!sampledOnce) {
      for (int i = 0; i < generator::kFailuresNeeded; i++) {
        lookAtEngine();
        sample();
      }
    }
  }
  caseHot = chipC >= CASE_HOT_C - (caseHot ? 5 : 0);

  measured = stateNow();
  // The receiver takes the first value as the main one.
  if (engine.known()) {
    report.values.add(sensorlink::kRunning, engine.running());
    report.values.add(sensorlink::kRunTime, engine.runS() / 60);
  }
  report.values.add(sensorlink::kRunHours, hoursNow());
  if (watch.voltageKnown()) report.values.add(sensorlink::kVoltage, watch.mv());
  if (watch.temperatureKnown()) {
    report.values.add(sensorlink::kTemperature, watch.tenths());
    // The second one is the case. Without the first it would be taken for the engine.
    report.values.add(sensorlink::kTemperature, lroundf(chipC * 10));
  }
  report.values.add(sensorlink::kServiceDue, measured.service);
  report.values.add(sensorlink::kAlarm, measured.alarm);
  report.values.add(sensorlink::kSensorFault, measured.fault);
}

void reported(bool delivered) {
  if (!delivered) return;
  told = measured;
  toldOnce = true;
}

void beforeRestart() { saveRun(); }

void setup() { beginNode(); }
void loop() { runNode(); }
