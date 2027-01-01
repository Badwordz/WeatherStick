// WeatherStick - shared data and settings
#pragma once
#include <Arduino.h>
#include "lang.h"

#define FW_NAME "WeatherStick"
#define FW_VER  "1.0.0"

enum Icon : uint8_t { IC_SUN, IC_MOON, IC_PARTLY, IC_PARTLY_NIGHT, IC_CLOUD, IC_FOG, IC_RAIN, IC_SNOW, IC_STORM };

struct Nu  { float temp, feels, wind, gust, press, precip; int hum, windDir, code; bool isDay; };
struct Dag { float tmax, tmin, regen; int pop, code; uint8_t wday, mday, mon; };
struct Uur { float t; int pop, code; float wind; int aqi, key; uint8_t h; };

// Everything that comes from the weather service. Kept in RTC memory, so it survives deep sleep
// and the screen shows the weather at once after waking up.
struct Weather {
  uint32_t magic;
  uint32_t okAt;                                  // time (UTC) of the last good update
  int32_t  utcOffset;                             // seconds, from the weather service
  Nu    nu;
  Dag   dag[14]; int dagN;
  Uur   uur[24]; int uurN;
  float uurGust[24];
  char  zonop[6], zononder[6];
  float uvMax, drukTrend, regenVandaag;
  float rrMmh[12]; uint16_t rrMin[12]; int rrN;   // rain per quarter hour: mm/h and minutes since midnight
  float aqiNu, pm25Nu;
  bool  heeftAq;
  // own warnings
  int   wrnN, wrnMax, wrnLvl[4]; char wrnTxt[4][64];
  // burn advice
  int   stookNu, stookRed; char stookRegel1[80], stookRegel2[80];
  int   blokCode[4], blokBft[4], blokAqi[4], blokStart[4], blokOff[4];
};
#define WX_MAGIC 0x57535432
extern Weather wx;
inline bool hasData() { return wx.magic == WX_MAGIC; }

struct Cfg {
  String ssid, pass, code, place;
  float  lat, lon;
  bool   motionWake, autoPage;
  uint8_t volume;                                 // 0 low, 1 normal, 2 loud
};
extern Cfg cfg;

// Data is fetched on core 0 and drawn on core 1
extern SemaphoreHandle_t dataMutex;
struct DataLock { DataLock() { xSemaphoreTake(dataMutex, portMAX_DELAY); } ~DataLock() { xSemaphoreGive(dataMutex); } };

bool localNow(struct tm& t);                      // local time at the weather location; false = not known yet

// ---- logic.cpp
Icon wmoIcon(int c, bool day);
const char* wmoTekst(int c);
bool isRegenCode(int c);
int  beaufort(float kmh);
int  regenIntensiteit(int c);
void berekenStook();
void berekenWaarschuwingen();
const char* dagKort(int i);
const char* kompas(float deg);
const char* rainHeadline(int nowMin, bool& wet, int& first);

// ---- speech text: one sentence group per request, with the page that belongs to it
struct Chunk { char txt[240]; uint8_t page; };
#define CHUNK_MAX 12
int buildReport(Chunk* q);
