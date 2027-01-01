// Promo screens with a made-up place and made-up weather (render.sh builds it with PROMO=1)
#define main host_main
#include "host.cpp"
#undef main
static void nice(int code, bool day, float t) {
  fill(code, day, t); wx.nu.feels = t + 1; wx.nu.hum = 62; wx.nu.press = 1018; wx.nu.wind = 22; wx.drukTrend = 1.2f; wx.uvMax = 5; wx.regenVandaag = 1.2f; strcpy(wx.zonop, "06:12"); strcpy(wx.zononder, "20:48");
  static const int C[14] = {2, 0, 1, 80, 61, 3, 2, 0, 0, 95, 80, 2, 1, 0}; static const int8_t X[14] = {22, 24, 25, 20, 17, 18, 21, 23, 26, 27, 19, 20, 22, 24}, N[14] = {13, 14, 15, 14, 11, 10, 12, 13, 15, 17, 12, 11, 12, 14}, P[14] = {20, 5, 0, 70, 90, 35, 15, 0, 5, 80, 65, 20, 10, 0};
  for (int i = 0; i < 14; i++) { wx.dag[i].code = C[i]; wx.dag[i].tmax = X[i]; wx.dag[i].tmin = N[i]; wx.dag[i].pop = P[i]; wx.dag[i].regen = 0; wx.dag[i].wday = (2 + i) % 7; wx.dag[i].mday = 12 + i; }
  static const int HC[8] = {2, 2, 80, 2, 1, 0, 2, 0};
  for (int i = 0; i < 24; i++) { int h = (14 + i) % 24; wx.uur[i].h = h; wx.uur[i].key = (12 + (14 + i) / 24) * 24 + h; wx.uur[i].t = 17.5f + 4.5f * sinf((h - 9) * 0.262f); wx.uur[i].pop = max(0, (int)(75 * expf(-(i - 7) * (i - 7) / 9.f))); wx.uur[i].code = HC[i / 3]; wx.uur[i].wind = i < 14 ? 22 : 15; wx.uurGust[i] = 35; }
  for (int i = 0; i < 9; i++) { static const float R[9] = {0, 0, .4f, 1.1f, 2.8f, 4.2f, 1.9f, .5f, 0}; wx.rrMmh[i] = R[i]; wx.rrMin[i] = 14 * 60 + 15 + i * 15; }
  berekenWaarschuwingen(); berekenStook();
}
int main() {
  c.setColorDepth(16); c.createSprite(SCW, SCH); drawInit(&c); cfg.place = "Port Nimbus"; v.batt = 88; gNow = 1778592120;      // Tue 12 May 14:22
  v.ms = 100000; nice(2, true, 21); page(P_NOW, "now"); page(P_DETAIL, "details"); page(P_RAIN, "rain"); page(P_HOURS, "hours"); page(P_WEEK1, "week"); page(P_BURN, "burn-advice", 120);
  v.speak = SPK_ON; v.level = .8f; page(P_NOW, "voice"); v.speak = SPK_OFF;
  v.ms = 120060; nice(95, true, 24); wx.dag[0].tmax = 27; wx.uurGust[3] = 92; for (auto& u : wx.uur) if (u.code == 80) u.code = 95; berekenWaarschuwingen(); page(P_NOW, "storm"); page(P_WARN, "warnings");
  nice(75, true, -3); wx.dag[0].tmax = -1; wx.dag[0].tmin = -4; page(P_NOW, "snow"); nice(0, false, 14); page(P_NOW, "night"); nice(0, true, 24); wx.dag[0].tmax = 26; page(P_NOW, "sun");
  drawPortal("WeatherStick-Setup", "48213957", T(T_SU_NEW)); shot("setup");
}
