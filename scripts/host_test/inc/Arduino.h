#pragma once
// Host stand-in for Arduino.h: enough for the game and the CHGame library's
// own simulator build (CHSIM).
#include <algorithm>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
using std::max;
using std::min;

uint32_t micros();
inline uint32_t millis() { return micros() / 1000; }
