// WeatherStick - drawing of all pages (no hardware access, so the same code renders on a PC for screenshots)
#pragma once
#include "data.h"
#ifdef HOST_RENDER
#include <lgfx/v1/LGFX_Sprite.hpp>
#else
#include <M5GFX.h>
#endif
typedef lgfx::LGFX_Sprite Cv;
#define SCW 240
#define SCH 135

enum Page : uint8_t { P_NOW, P_DETAIL, P_RAIN, P_WARN, P_HOURS, P_WEEK1, P_WEEK2, P_BURN, P_COUNT };
enum Speak : uint8_t { SPK_OFF, SPK_LOADING, SPK_ON };

struct View {
  uint8_t  page = P_NOW;
  uint32_t ms = 0;                 // animation time
  bool     usb = false, wifi = false, updateFailed = false;
  int      batt = 100;             // %
  uint8_t  speak = SPK_OFF;
  float    level = 0;              // loudness of the voice right now, 0..1
  const char* toast = nullptr;     // short message at the bottom
  const char* status = "";         // shown while there is no weather data yet
};

void drawInit(Cv* canvas);
void drawPage(const View& v);                      // whole frame
void drawSplash(const char* msg, uint32_t ms);
void drawPortal(const char* ap, const char* code, const char* reason);
