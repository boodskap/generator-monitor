// Stands in for the shared sensor_node.h: settings, a battery, and no radio.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);
void beforeRestart();

extern uint16_t fakeBatteryMv;
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
// The flash: one file is enough here
extern uint8_t fakeFile[64];
extern size_t fakeFileSize;
extern int fakeWrites;
inline bool readFile(const char*, void* data, size_t size) {
  if (fakeFileSize != size) return false;
  memcpy(data, fakeFile, size);
  return true;
}
inline bool writeFile(const char*, const void* data, size_t size) {
  memcpy(fakeFile, data, size);
  fakeFileSize = size;
  fakeWrites++;
  return true;
}
extern sensorlink::Items<sensorlink::kMaxSettings> fakeChanged;  // settings that differ from the first ones
inline int32_t setting(uint8_t code) {
  if (const sensorlink::Item* i = fakeChanged.find(code)) return i->value;
  for (const sensorlink::Item& i : PRODUCT_SETTINGS) if (i.code == code) return i.value;
  return 0;
}
inline void beginNode() { prepareSensor(); }
inline void runNode() {}
