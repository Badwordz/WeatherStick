#pragma once
// Host stand-in for the bits of Arduino/FreeRTOS that the screen and logic code use
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <string>
#include <algorithm>
using std::min; using std::max;
#define constrain(a, l, h) ((a) < (l) ? (l) : ((a) > (h) ? (h) : (a)))
typedef void* SemaphoreHandle_t;
#define portMAX_DELAY 0
inline int xSemaphoreTake(SemaphoreHandle_t, int) { return 1; }
inline int xSemaphoreGive(SemaphoreHandle_t) { return 1; }
struct String : std::string { using std::string::string; String() {} String(const char* s) : std::string(s) {}
  void replace(const char* a, const char* b) { size_t p = 0, n = strlen(a); while ((p = find(a, p)) != npos) { std::string::replace(p, n, b); p += strlen(b); } } };
