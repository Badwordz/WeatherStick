// Renders the pages in every language, checks that all texts fit and prints the spoken report (langs.sh)
#define main host_main
#include "host.cpp"
#undef main
int main() {
  c.setColorDepth(16); c.createSprite(SCW, SCH); drawInit(&c); v.ms = 100000; v.batt = 76;
  static const char* const PL[] = {"Port Nimbus", "'s-Hertogenbosch", "Düsseldorf", "Besançon", "北京"};
  for (lang = 0; lang < L_COUNT; lang++) {
    cfg.place = PL[lang]; std::string p = std::string(LANG_CODE[lang]) + "_";
    fill(2, true, 21); wx.dag[0].tmax = 36; wx.uurGust[3] = 92; wx.dag[0].regen = 55; berekenWaarschuwingen(); int pg = 0;
    for (const char* n : {"1now", "2details", "3rain", "4warn", "5hours", "6week"}) page(pg++, (p + n).c_str());
    page(P_BURN, (p + "7burn").c_str(), 100);
    { Chunk q[CHUNK_MAX]; fill(61, true, -6); int n = buildReport(q); for (int i = 0; i < n; i++) printf("%s [%d] %zu %s\n", LANG_CODE[lang], q[i].page, strlen(q[i].txt), q[i].txt); }
    drawPortal("WeatherStick-Setup", "48213957", T(T_SU_NEW)); shot((p + "8setup").c_str()); drawPortal("x", "1", T(T_SU_STOP));
    // all other texts and limits
    for (int id = T_W0; id <= T_WUNK; id++) { extern void chkFit(const char*, int, int); chkFit(T(id), 12, 200); }
    for (int id : {T_ST_START, T_ST_WIFI, T_ST_NOWIFI, T_ST_GET, T_ST_NONET, T_ST_PLACE, T_ST_RETRY, T_ST_VOICE, T_ST_SETUP}) drawSplash(T(id), v.ms);
    for (int w = 0; w < 6; w++) { int r; struct { float wi, aq, pr; int co; } Q[6] = {{5, 20, 1000, 0}, {30, 70, 1000, 0}, {30, 45, 1000, 0}, {30, 20, 1000, 45}, {14, 20, 1030, 0}, {14, -1, 1000, 0}};
      (void)r; fill(Q[w].co, true, 5); for (int i = 0; i < 24; i++) { wx.uur[i].wind = Q[w].wi; wx.uur[i].aqi = (int)Q[w].aq; wx.uur[i].code = Q[w].co; } wx.nu.wind = Q[w].wi; wx.nu.press = Q[w].pr; wx.aqiNu = Q[w].aq; wx.heeftAq = Q[w].aq >= 0; berekenStook(); v.page = P_BURN; drawPage(v); }
    fill(61, true, 5); for (int i = 0; i < 9; i++) wx.rrMmh[i] = i < 4 ? 1 : 0; page(P_RAIN, "tmp"); for (auto& x : wx.rrMmh) x = 1; page(P_RAIN, "tmp"); for (auto& x : wx.rrMmh) x = 0; page(P_RAIN, "tmp"); wx.rrN = 0; page(P_RAIN, "tmp");
    fill(66, true, -12); for (auto& u : wx.uur) u.code = 86; wx.uur[2].code = 66; for (int i = 0; i < 14; i++) wx.dag[i].regen = 0; berekenWaarschuwingen(); page(P_WARN, "tmp"); wx.uvMax = 9; wx.nu.hum = 60; wx.drukTrend = 2; page(P_DETAIL, "tmp"); wx.uvMax = 4; wx.nu.hum = 30; wx.drukTrend = 0; page(P_DETAIL, "tmp"); wx.uvMax = 12; page(P_DETAIL, "tmp"); wx.uvMax = 7; page(P_DETAIL, "tmp");
  }
}
