// Renders every page with sample data to shots/*.png via render.sh, using the firmware's own drawing code
#include "draw.h"
#include <string>
#include <time.h>
Weather wx; Cfg cfg; SemaphoreHandle_t dataMutex; uint32_t gNow = 1798796100;    // 1 Jan 2027 09:35 UTC
bool localNow(struct tm& t) { time_t x = gNow + 3600; gmtime_r(&x, &t); return true; }
static Cv c; static View v;
static void shot(const char* n) {
  FILE* f = fopen((std::string("shots/") + n + ".raw").c_str(), "wb"); const uint16_t* p = (const uint16_t*)c.getBuffer();
  for (int i = 0; i < SCW * SCH; i++) { uint16_t q = __builtin_bswap16(p[i]); uint8_t o[3] = {(uint8_t)((q >> 8) & 0xF8), (uint8_t)((q >> 3) & 0xFC), (uint8_t)(q << 3)}; fwrite(o, 1, 3, f); } fclose(f); }
static void page(int p, const char* n, int warm = 1) { v.page = p; for (int i = 0; i < warm; i++) { v.ms += 33; drawPage(v); } shot(n); }
static void fill(int code, bool day, float t) {
  memset(&wx, 0, sizeof wx); wx.magic = WX_MAGIC; wx.nu = {t, t - 4, 24, 41, 1009, 0.2f, 84, 235, code, day}; wx.dagN = 14; wx.uurN = 24;
  static const int C[14] = {61, 3, 2, 0, 71, 95, 45, 1, 80, 3, 2, 63, 0, 75};
  for (int i = 0; i < 14; i++) wx.dag[i] = {t + 2 + (i * 3) % 5, t - 5 - (i * 7) % 6, i == 0 ? 3.4f : 1, (i * 37 + 60) % 101, i ? C[i] : code, (uint8_t)((5 + i) % 7), (uint8_t)(1 + i), 1};
  for (int i = 0; i < 24; i++) { int h = (10 + i) % 24; wx.uur[i] = {t + 3 * sinf((h - 9) * 0.26f), (int)(50 + 45 * sinf(i * 0.5f)), C[(i / 3) % 7], 24.f - i * .6f, 22, (1 + (10 + i) / 24) * 24 + h, (uint8_t)h}; wx.uurGust[i] = 40; }
  strcpy(wx.zonop, "08:47"); strcpy(wx.zononder, "16:39"); wx.uvMax = 1; wx.drukTrend = -1.4f; wx.regenVandaag = 3.4f; wx.aqiNu = 22; wx.pm25Nu = 5; wx.heeftAq = true;
  static const float R[9] = {0, 0, .3f, 1.2f, 3.6f, 6.4f, 2, .4f, 0}; wx.rrN = 9; for (int i = 0; i < 9; i++) { wx.rrMmh[i] = R[i]; wx.rrMin[i] = 630 + i * 15; }
  berekenWaarschuwingen(); berekenStook(); }
int main() {
  c.setColorDepth(16); c.createSprite(SCW, SCH); drawInit(&c); cfg.place = "Port Nimbus"; v.ms = 100000; v.batt = 76;
  fill(61, true, 6);
  page(P_NOW, "01_now_rain"); page(P_DETAIL, "02_details"); page(P_RAIN, "03_rain"); page(P_HOURS, "04_hours"); page(P_WEEK1, "05_week1"); page(P_WEEK2, "06_week2"); page(P_BURN, "07_burn_ok", 120);
  wx.stookNu = 0; fill(95, true, 31); wx.dag[0].tmax = 36; wx.uurGust[3] = 92; wx.dag[0].regen = 55; berekenWaarschuwingen(); v.usb = true; v.ms = 120060; page(P_NOW, "08_now_storm"); page(P_WARN, "09_warnings");
  fill(0, true, 24); v.speak = SPK_ON; v.level = .8f; page(P_NOW, "10_now_sun_speaking"); fill(0, false, -12); v.speak = SPK_LOADING; page(P_NOW, "11_now_night"); v.speak = SPK_OFF;
  fill(75, true, -3); page(P_NOW, "12_now_snow"); fill(2, true, 12); page(P_NOW, "13_now_partly"); fill(45, true, 3); wx.nu.wind = 6; berekenStook(); page(P_NOW, "14_now_fog"); page(P_BURN, "15_burn_no", 200);
  fill(99, true, 18); v.toast = "No internet"; page(P_NOW, "16_toast"); v.toast = nullptr; fill(2, false, 8); page(P_NOW, "17_partly_night");
  drawSplash("Connecting to Wi-Fi...", v.ms); shot("18_splash"); drawPortal("WeatherStick-Setup", "48213957", T(T_SU_NEW)); shot("19_setup");
  fill(61, true, -6); Chunk q[CHUNK_MAX]; int n = buildReport(q); for (int i = 0; i < n; i++) printf("[%d] %zu %s\n", q[i].page, strlen(q[i].txt), q[i].txt);
}
