// WeatherStick - weather codes, warnings, burn advice and the text that is read aloud
#include "data.h"
#include "draw.h"

Icon wmoIcon(int c, bool dag) {
  if (c == 0 || c == 1) return dag ? IC_SUN : IC_MOON;
  if (c == 2) return dag ? IC_PARTLY : IC_PARTLY_NIGHT;
  if (c == 3) return IC_CLOUD;
  if (c == 45 || c == 48) return IC_FOG;
  if ((c >= 51 && c <= 67) || (c >= 80 && c <= 82)) return IC_RAIN;
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return IC_SNOW;
  if (c >= 95) return IC_STORM;
  return IC_CLOUD;
}

const char* wmoTekst(int c) {
  switch (c) {
    case 0: return T(T_W0);   case 1: return T(T_W1);   case 2: return T(T_W2);   case 3: return T(T_W3);
    case 45: return T(T_W45); case 48: return T(T_W48); case 51: return T(T_W51); case 53: return T(T_W53); case 55: return T(T_W55);
    case 56: case 57: return T(T_W56); case 61: return T(T_W61); case 63: return T(T_W63); case 65: return T(T_W65); case 66: case 67: return T(T_W66);
    case 71: return T(T_W71); case 73: return T(T_W73); case 75: return T(T_W75); case 77: return T(T_W77);
    case 80: return T(T_W80); case 81: return T(T_W81); case 82: return T(T_W82); case 85: return T(T_W85); case 86: return T(T_W86);
    case 95: return T(T_W95); case 96: return T(T_W96); case 99: return T(T_W99); default: return T(T_WUNK);
  }
}

bool isRegenCode(int c) {
  return (c >= 51 && c <= 67) || (c >= 80 && c <= 82) || c >= 95;
}

int beaufort(float kmh) {
  static const float g[] = {1, 6, 12, 20, 29, 39, 50, 62, 75, 89, 103, 118};
  int b = 0;
  while (b < 12 && kmh >= g[b]) b++;
  return b;
}

int regenIntensiteit(int c) {          // 1 = light drizzle ... 4 = heavy rain
  switch (c) {
    case 51: return 1;
    case 53: case 56: case 61: case 80: return 2;
    case 55: case 57: case 63: case 66: case 81: return 3;
    case 65: case 67: case 82: case 95: case 96: case 99: return 4;
    default: return 2;
  }
}

int blokVan(int h) {
  if (h >= 4 && h < 10) return 0;
  if (h >= 10 && h < 16) return 1;
  if (h >= 16 && h < 22) return 2;
  return 3;
}

int stookCode(float windKmh, float aqi, float druk, int weerCode, int* reden) {
  int bft = beaufort(windKmh);
  int code = 1, r = 0;
  if (bft <= 2) {                                   // Dutch RIVM Stookwijzer rule: wind force 2 or less = red
    code = 3; r = 1;
  } else {
    if (aqi >= 60)      { code = 3; r = 2; }
    else if (aqi >= 40) { code = 2; r = 3; }
    else if (aqi < 0 && bft <= 3) { code = 2; r = 6; }
    if ((weerCode == 45 || weerCode == 48) && code < 2) { code = 2; r = 4; }
    if (druk >= 1025.0f && bft <= 3 && code < 2)        { code = 2; r = 5; }
  }
  *reden = r;
  return code;
}

void berekenStook() {
  if (wx.uurN < 1) return;

  float wS[5] = {0, 0, 0, 0, 0}, aS[5] = {0, 0, 0, 0, 0};
  int wN[5] = {0, 0, 0, 0, 0}, aN[5] = {0, 0, 0, 0, 0};
  bool mist[5] = {false, false, false, false, false};
  int k = 0;
  int eerste[5] = {-1, -1, -1, -1, -1};
  for (int i = 0; i < wx.uurN; i++) {
    if (i > 0 && blokVan(wx.uur[i].h) != blokVan(wx.uur[i - 1].h)) k++;
    if (k > 3) break;
    if (eerste[k] < 0) eerste[k] = i;
    wS[k] += wx.uur[i].wind; wN[k]++;
    if (wx.uur[i].aqi >= 0) { aS[k] += wx.uur[i].aqi; aN[k]++; }
    if (wx.uur[i].code == 45 || wx.uur[i].code == 48) mist[k] = true;
  }

  static const int START[4] = {4, 10, 16, 22};
  int b0 = blokVan(wx.uur[0].h);
  int redBlok0 = 0;
  for (int j = 0; j < 4; j++) {
    int blk = (b0 + j) % 4;
    wx.blokStart[j] = START[blk];
    wx.blokOff[j] = 0;
    if (eerste[j] >= 0) {
      int d = wx.uur[eerste[j]].key / 24 - wx.uur[0].key / 24;
      if (d < 0) d = 1;                                   // next month
      wx.blokOff[j] = (d > 2) ? 2 : d;
    }
    if (wN[j] == 0) { wx.blokCode[j] = 0; wx.blokBft[j] = 0; wx.blokAqi[j] = -1; continue; }
    float w = wS[j] / wN[j];
    float a = aN[j] ? aS[j] / aN[j] : -1.0f;
    int red;
    wx.blokCode[j] = stookCode(w, a, wx.nu.press, mist[j] ? 45 : 0, &red);
    wx.blokBft[j] = beaufort(w);
    wx.blokAqi[j] = (a < 0) ? -1 : (int)lroundf(a);
    if (j == 0) redBlok0 = red;
  }

  // now: the worse of the current situation and the current 6-hour block
  float aqNu = wx.heeftAq ? wx.aqiNu : -1.0f;
  int redNu;
  int cNu = stookCode(wx.nu.wind, aqNu, wx.nu.press, wx.nu.code, &redNu);
  wx.stookNu = cNu; wx.stookRed = redNu;
  if (wx.blokCode[0] > cNu) { wx.stookNu = wx.blokCode[0]; wx.stookRed = redBlok0; }

  int bft = beaufort(wx.nu.wind);
  int aq = (aqNu < 0) ? -1 : (int)lroundf(aqNu);
  switch (wx.stookRed) {
    case 1:
      snprintf(wx.stookRegel1, sizeof(wx.stookRegel1), T(T_B1A), bft);
      snprintf(wx.stookRegel2, sizeof(wx.stookRegel2), "%s", T(T_B1B));
      break;
    case 2:
      snprintf(wx.stookRegel1, sizeof(wx.stookRegel1), T(T_B2A), aq);
      snprintf(wx.stookRegel2, sizeof(wx.stookRegel2), "%s", T(T_B2B));
      break;
    case 3:
      snprintf(wx.stookRegel1, sizeof(wx.stookRegel1), T(T_B3A), aq);
      snprintf(wx.stookRegel2, sizeof(wx.stookRegel2), "%s", T(T_B3B));
      break;
    case 4:
      snprintf(wx.stookRegel1, sizeof(wx.stookRegel1), "%s", T(T_B4A));
      snprintf(wx.stookRegel2, sizeof(wx.stookRegel2), "%s", T(T_B4B));
      break;
    case 5:
      snprintf(wx.stookRegel1, sizeof(wx.stookRegel1), "%s", T(T_B5A));
      snprintf(wx.stookRegel2, sizeof(wx.stookRegel2), "%s", T(T_B1B));
      break;
    case 6:
      snprintf(wx.stookRegel1, sizeof(wx.stookRegel1), "%s", T(T_B6A));
      snprintf(wx.stookRegel2, sizeof(wx.stookRegel2), "%s", T(T_B6B));
      break;
    default:
      snprintf(wx.stookRegel1, sizeof(wx.stookRegel1), T(T_B0A), bft);
      if (aq >= 0) snprintf(wx.stookRegel2, sizeof(wx.stookRegel2), "%s", T(T_B0B));
      else         snprintf(wx.stookRegel2, sizeof(wx.stookRegel2), "%s", T(T_B0C));
      break;
  }
}

static void voegWaarschuwing(int lvl, const char* t) {
  if (lvl <= 0) return;
  if (wx.wrnN >= 4) { if (lvl <= wx.wrnLvl[3]) return; wx.wrnN = 3; }
  int p = wx.wrnN++;
  wx.wrnLvl[p] = lvl;
  strncpy(wx.wrnTxt[p], t, sizeof(wx.wrnTxt[p]) - 1);
  wx.wrnTxt[p][sizeof(wx.wrnTxt[p]) - 1] = 0;
  while (p > 0 && wx.wrnLvl[p] > wx.wrnLvl[p - 1]) {                 // highest level on top
    int tl = wx.wrnLvl[p]; wx.wrnLvl[p] = wx.wrnLvl[p - 1]; wx.wrnLvl[p - 1] = tl;
    char tmp[64]; memcpy(tmp, wx.wrnTxt[p], 64); memcpy(wx.wrnTxt[p], wx.wrnTxt[p - 1], 64); memcpy(wx.wrnTxt[p - 1], tmp, 64);
    p--;
  }
}

void berekenWaarschuwingen() {
  wx.wrnN = 0;
  char t[64];

  float gust = wx.nu.gust;
  for (int i = 0; i < wx.uurN; i++) gust = max(gust, wx.uurGust[i]);
  int lv = gust >= 110 ? 3 : (gust >= 90 ? 2 : (gust >= 75 ? 1 : 0));
  snprintf(t, sizeof(t), T(T_WN_GUST), lroundf(gust));
  voegWaarschuwing(lv, t);

  int onw = (wx.nu.code >= 95) ? (wx.nu.code >= 96 ? 2 : 1) : 0;
  for (int i = 0; i < wx.uurN; i++) if (wx.uur[i].code >= 95) onw = max(onw, wx.uur[i].code >= 96 ? 2 : 1);
  voegWaarschuwing(onw, onw >= 2 ? T(T_WN_HAIL) : T(T_WN_THUN));

  float tmax = -99, tmin = 99, regen = 0;
  for (int i = 0; i < wx.dagN && i < 2; i++) {
    tmax = max(tmax, wx.dag[i].tmax); tmin = min(tmin, wx.dag[i].tmin); regen = max(regen, wx.dag[i].regen);
  }
  lv = tmax >= 38 ? 3 : (tmax >= 35 ? 2 : (tmax >= 30 ? 1 : 0));
  snprintf(t, sizeof(t), T(T_WN_HEAT), lroundf(tmax));
  voegWaarschuwing(lv, t);

  lv = tmin <= -15 ? 3 : (tmin <= -10 ? 2 : (tmin <= -5 ? 1 : 0));
  snprintf(t, sizeof(t), T(T_WN_COLD), lroundf(tmin));
  voegWaarschuwing(lv, t);

  lv = regen >= 80 ? 3 : (regen >= 50 ? 2 : (regen >= 25 ? 1 : 0));
  snprintf(t, sizeof(t), T(T_WN_RAIN), lroundf(regen));
  voegWaarschuwing(lv, t);

  int gl = 0, sn = 0;
  for (int i = 0; i < wx.uurN; i++) {
    int c = wx.uur[i].code;
    if (c == 56 || c == 57 || c == 66 || c == 67) gl = 2;
    if (c == 75 || c == 86) sn = 1;
  }
  voegWaarschuwing(gl, T(T_WN_ICE));
  voegWaarschuwing(sn, T(T_WN_SNOW));

  wx.wrnMax = wx.wrnN > 0 ? wx.wrnLvl[0] : 0;
}

const char* dagKort(int i) { return T(T_D0 + ((i % 7) + 7) % 7); }
const char* kompas(float deg) { return T(T_K0 + (((int)((deg + 22.5f) / 45.0f)) & 7)); }

// "Rain in 20 min", "Dry next 2 hours" ... first = the step that is going on now
const char* rainHeadline(int nowMin, bool& wet, int& first) {
  static char b[64];
  auto dist = [&](int i) { int d = (int)wx.rrMin[i] - nowMin; if (d < -720) d += 1440; if (d > 720) d -= 1440; return d; };
  first = 0;
  for (int i = 0; i < wx.rrN; i++) if (dist(i) <= 0) first = i;
  bool now = wx.rrMmh[first] >= 0.1f;
  int j = -1;
  for (int i = first + 1; i < wx.rrN; i++) if ((wx.rrMmh[i] >= 0.1f) != now) { j = i; break; }
  wet = now || j >= 0;
  if (now && j >= 0)  snprintf(b, sizeof(b), T(T_R_DRYAT), wx.rrMin[j] / 60, wx.rrMin[j] % 60);
  else if (now)       snprintf(b, sizeof(b), "%s", T(T_R_2H));
  else if (j >= 0)    snprintf(b, sizeof(b), T(T_R_IN), max(1, dist(j)));
  else                snprintf(b, sizeof(b), "%s", T(T_R_NONE));
  return b;
}

// ---------------------------------------------------------------- the weather report that is read aloud
static Chunk* cq; static int cn;
static void say(uint8_t page, const char* t) {         // glue short sentences of the same page together: fewer requests, fewer pauses
  if (cn > 0 && cq[cn - 1].page == page && strlen(cq[cn - 1].txt) + 1 + strlen(t) < 95) { strcat(cq[cn - 1].txt, " "); strcat(cq[cn - 1].txt, t); return; }
  if (cn < CHUNK_MAX) { cq[cn].page = page; snprintf(cq[cn].txt, sizeof(cq[cn].txt), "%s", t); cn++; }
}
static const char* deg(float f, char* o) { long v = lroundf(f); snprintf(o, 24, "%s%ld", v < 0 ? T(T_V_MINUS) : "", labs(v)); return o; }

int buildReport(Chunk* q) {
  cq = q; cn = 0;
  char b[240], a1[24], a2[24];
  if (!hasData()) { say(P_NOW, T(T_V_NODATA)); return cn; }
  const Nu& n = wx.nu;
  if (cfg.place.length()) { snprintf(b, sizeof(b), T(T_V_PLACE), cfg.place.c_str()); say(P_NOW, b); }
  snprintf(b, sizeof(b), T(T_V_NOW), deg(n.temp, a1), deg(n.feels, a2)); say(P_NOW, b);
  snprintf(b, sizeof(b), lang == L_ZH ? "%s。" : "%s.", wmoTekst(n.code)); say(P_NOW, b);
  if (wx.dagN > 0) {
    bool up = lang == L_DE;                                // German: "between low and high"
    snprintf(b, sizeof(b), T(T_V_TODAY), deg(up ? wx.dag[0].tmin : wx.dag[0].tmax, a1), deg(up ? wx.dag[0].tmax : wx.dag[0].tmin, a2)); say(P_NOW, b);
  }
  snprintf(b, sizeof(b), T(T_V_WIND), T(T_V_K0 + (((int)((n.windDir + 22.5f) / 45.0f)) & 7)), beaufort(n.wind)); say(P_DETAIL, b);
  snprintf(b, sizeof(b), T(T_V_HUM), n.hum); say(P_DETAIL, b);
  int mm10 = lroundf(wx.regenVandaag * 10);
  if (mm10 >= 1) {
    if (mm10 % 10) snprintf(a1, sizeof(a1), "%d%s%d", mm10 / 10, T(T_V_POINT), mm10 % 10); else snprintf(a1, sizeof(a1), "%d", mm10 / 10);
    snprintf(b, sizeof(b), T(T_V_RAIN), a1); say(P_RAIN, b);
  } else say(P_RAIN, T(T_V_DRY));
  for (int i = 0; i < wx.wrnN && i < 2; i++) {
    String s(wx.wrnTxt[i]); s.replace("km/h", T(T_V_KMH)); s.replace("km/u", T(T_V_KMH)); s.replace(" mm", T(T_V_MM)); s.replace("公里/小时", T(T_V_KMH));
    if (lroundf(min(wx.dag[0].tmin, wx.dagN > 1 ? wx.dag[1].tmin : 99.0f)) < 0) s.replace("-", T(T_V_MINUS));
    snprintf(b, sizeof(b), lang == L_ZH ? "%s%s。" : "%s%s.", i ? "" : T(T_V_WARN), s.c_str()); say(P_WARN, b);
  }
  if (wx.dagN > 1) { snprintf(b, sizeof(b), T(T_V_TOM), wmoTekst(wx.dag[1].code), deg(wx.dag[1].tmin, a1), deg(wx.dag[1].tmax, a2)); say(P_WEEK1, b); }
  return cn;
}
