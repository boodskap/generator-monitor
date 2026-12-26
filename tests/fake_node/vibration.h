// Stands in for the accelerometer: shakes as much as the test says, and takes a second to look.
#pragma once
#include "Arduino.h"
extern float fakeShakeMg;
namespace vibration {
inline void powerOff() {}
inline float measure() {
  delay(1000);
  return fakeShakeMg;
}
}  // namespace vibration
