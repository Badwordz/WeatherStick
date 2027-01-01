// WeatherStick - drawing of all pages on a 240x135 canvas
#include "draw.h"
#include "fonts.h"

#define F9   (&lgfx::fonts::DejaVu9)
#define F12  (&lgfx::fonts::DejaVu12)
#define F18  (&lgfx::fonts::DejaVu18)
#define F56  (&lgfx::fonts::DejaVu56)
#define WIT  0xFFFF

static Cv* cv;
static uint16_t* fb;                                // pixels of the canvas (byte-swapped rgb565)
static uint16_t* bgBuf;                             // background of the current theme, same format (in PSRAM)
static uint16_t gradLUT[SCH];
static uint8_t gR[SCH], gG[SCH], gB[SCH];

static inline uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
static inline uint16_t blend565(uint16_t a, uint16_t b, int pct) {   // pct = % of b
  int ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
  int br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
  return ((ar + (br - ar) * pct / 100) << 11) | ((ag + (bg - ag) * pct / 100) << 5) | (ab + (bb - ab) * pct / 100);
}
static inline void setPx(int x, int y, uint16_t c) { if ((unsigned)x < SCW && (unsigned)y < SCH) fb[y * SCW + x] = __builtin_bswap16(c); }
static inline uint16_t getPx(int x, int y) { return ((unsigned)x < SCW && (unsigned)y < SCH) ? __builtin_bswap16(fb[y * SCW + x]) : 0; }
static inline uint16_t bgPix(int x, int y) { x = constrain(x, 0, SCW - 1); y = constrain(y, 0, SCH - 1); return __builtin_bswap16(bgBuf[y * SCW + x]); }

// ---------------------------------------------------------------- background: gradient with dithering
static uint32_t themeKey = 0;
static void setGradient(uint8_t r1, uint8_t g1, uint8_t b1, uint8_t r2, uint8_t g2, uint8_t b2) {
  uint32_t key = 0x80000000u | (uint32_t)(r1 * 7 + g1 * 13 + b1 * 29) << 16 | (uint32_t)(r2 * 7 + g2 * 13 + b2 * 29);
  if (key == themeKey) return;
  themeKey = key;
  static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
  for (int y = 0; y < SCH; y++) {
    int t = y * 256 / (SCH - 1);
    gR[y] = (r1 * (256 - t) + r2 * t) >> 8; gG[y] = (g1 * (256 - t) + g2 * t) >> 8; gB[y] = (b1 * (256 - t) + b2 * t) >> 8;
    gradLUT[y] = rgb(gR[y], gG[y], gB[y]);
    for (int x = 0; x < SCW; x++) {
      int d = BAYER[((y & 3) << 2) | (x & 3)];
      int r5 = min((gR[y] + (d >> 1)) >> 3, 31), g6 = min((gG[y] + (d >> 2)) >> 2, 63), b5 = min((gB[y] + (d >> 1)) >> 3, 31);
      bgBuf[y * SCW + x] = __builtin_bswap16((uint16_t)((r5 << 11) | (g6 << 5) | b5));
    }
  }
}
static void themeFor(Icon ic) {
  switch (ic) {
    case IC_SUN:          setGradient(48, 135, 225, 14, 48, 120); break;
    case IC_PARTLY:       setGradient(66, 122, 185, 24, 54, 106); break;
    case IC_MOON:
    case IC_PARTLY_NIGHT: setGradient(10, 22, 58, 2, 5, 14);      break;
    case IC_CLOUD:        setGradient(98, 113, 134, 44, 54, 72);  break;
    case IC_FOG:          setGradient(112, 118, 125, 58, 64, 72); break;
    case IC_RAIN:         setGradient(58, 70, 90, 18, 26, 42);    break;
    case IC_SNOW:         setGradient(112, 128, 150, 54, 66, 90); break;
    case IC_STORM:        setGradient(50, 38, 72, 12, 9, 26);     break;
  }
}
static void clearBg() { memcpy(fb, bgBuf, SCW * SCH * 2); }

// ---------------------------------------------------------------- text. align: 0 left, 1 centre, 2 right
// Plain text uses the library fonts. Accents and Chinese get a font of the same size that has those letters.
static int useFont(const char* s, const lgfx::IFont* f) {             // returns how much higher the text has to start
  int hi = 0;
  for (const uint8_t* p = (const uint8_t*)s; *p; p++) { if (*p >= 0xE2) { hi = 2; break; } if (*p >= 0x80) hi = 1; }
  if (!hi) { cv->setFont(f); return 0; }
  if (hi == 1) { cv->setFont(f == F9 ? &ui9 : (f == F12 ? &ui12 : &ui18)); return f == F9 ? UI9_LIFT : (f == F12 ? UI12_LIFT : UI18_LIFT); }
  cv->setFont(f == F9 ? &lgfx::fonts::efontCN_12 : (f == F12 ? &lgfx::fonts::efontCN_14 : &lgfx::fonts::efontCN_16_b)); return f == F9 ? 2 : (f == F12 ? 1 : 0);
}
static int textW(const char* s, const lgfx::IFont* f) { useFont(s, f); return cv->textWidth(s); }
static int txt(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, int align = 0) {
  int lift = useFont(s, f); cv->setTextColor(col);
  int w = cv->textWidth(s);
  if (align == 1) x -= w / 2; else if (align == 2) x -= w;
#ifdef HOST_RENDER
  if (x < 0 || x + w > SCW) printf("OFF SCREEN %s: '%s' %d..%d\n", LANG_CODE[lang], s, x, x + w);
#endif
  cv->drawString(s, x, y - lift);
  return w;
}
// centred text that has to fit: takes a smaller font if needed
static void txtFit(const char* s, int cx, int y, int maxW, const lgfx::IFont* f, uint16_t col) {
  if (f == F18 && textW(s, f) > maxW) { f = F12; y += 3; }
  if (f == F12 && textW(s, f) > maxW) { f = F9; y += 2; }
#ifdef HOST_RENDER
  if (textW(s, f) > maxW) printf("TOO WIDE %s: '%s' %d > %d\n", LANG_CODE[lang], s, textW(s, f), maxW);
#endif
  txt(s, cx, y, f, col, 1);
}
static int txtSh(const char* s, int x, int y, const lgfx::IFont* f, uint16_t col, int align = 0) {   // with a soft shadow
  txt(s, x + 1, y + 1, f, blend565(gradLUT[constrain(y + 8, 0, SCH - 1)], 0x0000, 60), align);
  return txt(s, x, y, f, col, align);
}
static void ring(int cx, int cy, int r, int dik, uint16_t col) { for (int t = 0; t < dik; t++) cv->drawCircle(cx, cy, r - t, col); }
// number with a drawn degree sign (the DejaVu fonts have no working one)
static int txtDeg(const char* prefix, float val, int x, int y, const lgfx::IFont* f, uint16_t col, int align = 0) {
  char s[28]; snprintf(s, sizeof(s), "%s%ld", prefix, lroundf(val));
  cv->setFont(f); int fh = cv->fontHeight(), r = max(1, fh / 8);
  int lift = useFont(s, f); cv->setTextColor(col); int w = cv->textWidth(s), total = w + 2 + 2 * r;
  if (align == 1) x -= w / 2; else if (align == 2) x -= total;                 // centred on the digits
  cv->drawString(s, x, y - lift);
  ring(x + w + 1 + r, y + fh * 30 / 100, r, max(1, r / 3), col);
  return total;
}

// ---------------------------------------------------------------- icons and animated scenes (from WeatherStation)
static void tekenWolk(lgfx::LovyanGFX* g, int cx, int cy, int s, uint16_t col) {
  g->fillCircle(cx - s * 20 / 100, cy + s * 6 / 100,  s * 17 / 100, col);
  g->fillCircle(cx + s * 2 / 100,  cy - s * 8 / 100,  s * 24 / 100, col);
  g->fillCircle(cx + s * 24 / 100, cy + s * 8 / 100,  s * 15 / 100, col);
  g->fillRect(cx - s * 20 / 100, cy + s * 6 / 100, s * 44 / 100, s * 17 / 100, col);
}

static void tekenZonKlein(lgfx::LovyanGFX* g, int cx, int cy, int s, float frame) {
  const uint16_t GEEL = rgb(255, 205, 40);
  int r = s * 20 / 100; if (r < 3) r = 3;
  float w = s / 60.0f; if (w < 0.8f) w = 0.8f;
  for (int i = 0; i < 8; i++) {
    float a = (i * 45 + frame * 2.0f) * 0.0174533f;
    float c = cosf(a), sn = sinf(a);
    g->drawWideLine(cx + c * (r + s * 0.08f), cy + sn * (r + s * 0.08f),
                    cx + c * (r + s * 0.20f), cy + sn * (r + s * 0.20f), w, GEEL);
  }
  g->fillCircle(cx, cy, r, GEEL);
}

static float maanFase() {
  time_t t = time(nullptr);
  if (t < 1700000000) return 0.5f;
  double d = ((double)t - 947182440.0) / 86400.0;      // days since the new moon of 6 Jan 2000
  double f = fmod(d / 29.530588853, 1.0);
  if (f < 0) f += 1.0;
  return (float)f;
}

static void tekenMaanFase(lgfx::LovyanGFX* g, int cx, int cy, int r, float fase) {
  const uint16_t LICHT = rgb(244, 242, 214), DONKER = rgb(46, 54, 84), KRATER = rgb(206, 204, 176);
  float k = cosf(fase * 6.2831853f);
  bool wassend = fase < 0.5f;
  static const int8_t CR[5][3] = {{-30, -20, 20}, {20, 35, 15}, {38, -30, 11}, {-10, 5, 9}, {-38, 28, 10}};
  for (int y = cy - r - 1; y <= cy + r + 1; y++) {
    float dy = y - cy;
    float hw = sqrtf(max(0.0f, (float)r * r - dy * dy));
    float xt = k * hw;
    for (int x = cx - r - 1; x <= cx + r + 1; x++) {
      float dx = x - cx;
      float dist = sqrtf(dx * dx + dy * dy);
      float cov = r + 0.5f - dist;
      if (cov <= 0) continue;
      if (cov > 1) cov = 1;
      float lit = wassend ? (dx - xt + 0.5f) : (-xt - dx + 0.5f);
      if (lit < 0) lit = 0;
      if (lit > 1) lit = 1;
      uint16_t c = LICHT;
      if (r >= 10) {
        for (int q = 0; q < 5; q++) {
          float qx = x - (cx + CR[q][0] * r / 100.0f), qy = y - (cy + CR[q][1] * r / 100.0f);
          float qr = CR[q][2] * r / 100.0f;
          if (qx * qx + qy * qy < qr * qr) { c = KRATER; break; }
        }
      }
      float rd = dist / r;                                    // slightly darker towards the edge
      c = blend565(c, 0x0000, (int)(rd * rd * 14));
      c = blend565(DONKER, c, (int)(lit * 100));
      if (cov < 1) c = blend565(bgPix(x, y), c, (int)(cov * 100));
      setPx(x, y, c);
    }
  }
}

static void tekenMaanKlein(lgfx::LovyanGFX* g, int cx, int cy, int s) {
  int r = s * 24 / 100; if (r < 3) r = 3;
  tekenMaanFase(g, cx, cy, r, maanFase());
}

static void wolkKleuren(int type, bool flits, uint16_t* hoog, uint16_t* basis, uint16_t* schaduw) {
  switch (type) {
    case 1: *hoog = rgb(172, 182, 200); *basis = rgb(136, 147, 168); *schaduw = rgb(98, 108, 128);  break;
    case 2: *hoog = rgb(118, 120, 146); *basis = rgb(84, 86, 110);   *schaduw = rgb(52, 53, 76);    break;
    case 3: *hoog = rgb(240, 246, 253); *basis = rgb(210, 220, 234); *schaduw = rgb(166, 178, 200); break;
    case 4: *hoog = rgb(205, 214, 235); *basis = rgb(160, 172, 200); *schaduw = rgb(112, 126, 158); break;
    case 5: *hoog = rgb(205, 208, 212); *basis = rgb(170, 175, 182); *schaduw = rgb(135, 140, 150); break;
    default: *hoog = rgb(255, 255, 255); *basis = rgb(226, 233, 243); *schaduw = rgb(176, 190, 212); break;
  }
  if (flits) {
    *hoog = blend565(*hoog, WIT, 50);
    *basis = blend565(*basis, WIT, 40);
    *schaduw = blend565(*schaduw, WIT, 30);
  }
}

static void tekenWolkPro(lgfx::LovyanGFX* g, float cx, float cy, int s, int type, bool flits) {
  static const int8_t PUF[10][3] = {{-30, 6, 15}, {-17, -4, 19}, {-2, -12, 24}, {14, -8, 21}, {28, 0, 17},
                                    {40, 8, 12}, {-41, 9, 11}, {-8, 8, 20}, {10, 9, 18}, {-22, 10, 14}};
  uint16_t hi, ba, sh;
  wolkKleuren(type, flits, &hi, &ba, &sh);
  float ytop = cy - 0.42f * s, ybase = cy + 0.27f * s;
  float span = ybase - ytop;
  int hh = g->height();
  for (int pass = 0; pass < 2; pass++) {          // pass 0: soft edges, pass 1: fill on top
    for (int i = 0; i < 10; i++) {
      float px = cx + PUF[i][0] * s / 100.0f, py = cy + PUF[i][1] * s / 100.0f, r = PUF[i][2] * s / 100.0f;
      float shift = PUF[i][0] * 0.0013f;          // slightly lighter on the left, darker on the right
      int ri = (int)r;
      for (int dy = -ri; dy <= ri; dy++) {
        int yy = (int)(py + dy);
        if (yy > ybase || yy < 0 || yy >= hh) continue;
        float hw = sqrtf(r * r - (float)dy * dy);
        float t = (yy - ytop) / span + shift;
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        uint16_t c = (t < 0.5f) ? blend565(hi, ba, (int)(t * 200)) : blend565(ba, sh, (int)((t - 0.5f) * 200));
        float xlf = px - hw, xrf = px + hw;
        int xl = (int)ceilf(xlf), xr = (int)floorf(xrf);
        if (xr < xl) continue;
        if (pass == 0) {
          int cl = (int)((xl - xlf) * 100.0f), cr = (int)((xrf - xr) * 100.0f);
          if (cl > 3) setPx(xl - 1, yy, blend565(getPx(xl - 1, yy), c, cl));
          if (cr > 3) setPx(xr + 1, yy, blend565(getPx(xr + 1, yy), c, cr));
        } else {
          g->drawFastHLine(xl, yy, xr - xl + 1, c);
        }
      }
    }
  }
}

static void tekenGloed(lgfx::LovyanGFX* g, int cx, int cy, int R, uint16_t kleur, int amax) {
  int x0 = max(0, cx - R), x1 = min((int)g->width() - 1, cx + R);
  int y0 = max(0, cy - R), y1 = min((int)g->height() - 1, cy + R);
  long R2 = (long)R * R;
  for (int y = y0; y <= y1; y++) {
    for (int x = x0; x <= x1; x++) {
      long dx = x - cx, dy = y - cy;
      long d2 = dx * dx + dy * dy;
      if (d2 >= R2) continue;
      long t = (R2 - d2) * 256 / R2;                 // 0..256
      int pct = (int)((amax * ((t * t) >> 8)) >> 8);
      if (pct < 1) continue;
      setPx(x, y, blend565(bgPix(x, y), kleur, pct));
    }
  }
}

static void tekenZonPro(lgfx::LovyanGFX* g, int cx, int cy, int r, float frame) {
  int puls = (int)(sinf(frame * 0.07f) * 2.5f);
  tekenGloed(g, cx, cy, r * 22 / 10 + puls, rgb(255, 222, 90), 60);

  float w = r / 11.0f; if (w < 1.2f) w = 1.2f;
  for (int i = 0; i < 12; i++) {
    float a = (i * 30 + frame * 0.8f) * 0.0174533f;
    float c = cosf(a), sn = sinf(a);
    float r0 = r * 1.25f;
    float r1 = r + ((i % 2 == 0) ? r * 0.95f : r * 0.55f);
    g->drawWideLine(cx + c * r0, cy + sn * r0, cx + c * r1, cy + sn * r1, w, rgb(255, 214, 70));
  }

  // core with smooth radial gradient and soft edge (no concentric rings)
  for (int y = cy - r - 1; y <= cy + r + 1; y++) {
    for (int x = cx - r - 1; x <= cx + r + 1; x++) {
      float dx = x - cx, dy = y - cy;
      float cov = r + 0.5f - sqrtf(dx * dx + dy * dy);
      if (cov <= 0) continue;
      if (cov > 1) cov = 1;
      float hx = x - (cx - r * 0.25f), hy = y - (cy - r * 0.28f);
      float t = sqrtf(hx * hx + hy * hy) / (r * 1.45f);
      if (t > 1) t = 1;
      int cg, cb;
      if (t < 0.5f) { float f = t / 0.5f;          cg = 246 + (int)((205 - 246) * f); cb = 180 + (int)((60 - 180) * f); }
      else          { float f = (t - 0.5f) / 0.5f; cg = 205 + (int)((150 - 205) * f); cb = 60 + (int)((20 - 60) * f); }
      uint16_t c = rgb(255, cg, cb);
      if (cov < 1) c = blend565(bgPix(x, y), c, (int)(cov * 100));
      setPx(x, y, c);
    }
  }
}

static void tekenMaanPro(lgfx::LovyanGFX* g, int cx, int cy, int r) {
  float fase = maanFase();
  float verlicht = 0.5f - 0.5f * cosf(fase * 6.2831853f);
  tekenGloed(g, cx, cy, r * 20 / 10, rgb(180, 195, 255), 12 + (int)(36 * verlicht));
  tekenMaanFase(g, cx, cy, r, fase);
}

static int stormFase(int frame) {             // 2 = flash, 1 = afterglow, 0 = dark
  int ph = frame % 100;
  if (ph < 4 || (ph >= 7 && ph < 10)) return 2;
  if (ph < 24) return 1;
  return 0;
}

static void tekenBliksem(lgfx::LovyanGFX* g, int cx, int top, int grond, int strike, int fase) {
  uint32_t sd = (uint32_t)strike * 2654435761u + 12345u;
  auto rr = [&](int n) { sd = sd * 1664525u + 1013904223u; return (int)((sd >> 16) % (uint32_t)n); };
  const int N = 8;
  float px[N + 1], py[N + 1];
  px[0] = cx + rr(31) - 15;
  py[0] = top;
  for (int i = 1; i <= N; i++) {
    px[i] = px[i - 1] + rr(17) - 8;
    py[i] = top + (grond - top) * i / (float)N;
  }
  int bs = 2 + rr(3);                              // branching
  int dir = rr(2) ? 1 : -1;
  float bx[4], by[4];
  bx[0] = px[bs]; by[0] = py[bs];
  for (int i = 1; i < 4; i++) { bx[i] = bx[i - 1] + dir * (4 + rr(7)); by[i] = by[i - 1] + 9 + rr(6); }

  uint16_t glow = blend565(bgPix(cx, (top + grond) / 2), rgb(255, 235, 120), 40);
  for (int i = 0; i < N; i++) {
    if (fase == 2) {
      g->drawWideLine(px[i], py[i], px[i + 1], py[i + 1], 2.4f, glow);
      g->drawWideLine(px[i], py[i], px[i + 1], py[i + 1], 0.8f, rgb(255, 252, 232));
    } else {
      g->drawWideLine(px[i], py[i], px[i + 1], py[i + 1], 0.7f, rgb(235, 205, 100));
    }
  }
  for (int i = 0; i < 3; i++) {
    if (fase == 2) {
      g->drawWideLine(bx[i], by[i], bx[i + 1], by[i + 1], 1.4f, glow);
      g->drawWideLine(bx[i], by[i], bx[i + 1], by[i + 1], 0.5f, rgb(255, 250, 225));
    } else {
      g->drawWideLine(bx[i], by[i], bx[i + 1], by[i + 1], 0.5f, rgb(220, 190, 95));
    }
  }
}

static void tekenSplat(lgfx::LovyanGFX* g, float x, float y, uint16_t kleur, int pct) {
  int xi = (int)floorf(x), yi = (int)floorf(y);
  float fx = x - xi, fy = y - yi;
  for (int j = 0; j < 2; j++) {
    for (int i = 0; i < 2; i++) {
      float wgt = (i ? fx : 1.0f - fx) * (j ? fy : 1.0f - fy);
      int p = (int)(pct * wgt);
      if (p < 3) continue;
      setPx(xi + i, yi + j, blend565(bgPix(xi + i, yi + j), kleur, p));
    }
  }
}

static void tekenIcoonAnim(lgfx::LovyanGFX* g, int cx, int cy, int s, Icon ic, float frame) {
  const uint16_t DRUP = rgb(110, 175, 255);
  float bob = sinf(frame * 0.09f) * 0.035f * s;
  int sc = s * 80 / 100;                         // scale of the fluffy cloud
  switch (ic) {
    case IC_SUN:  tekenZonKlein(g, cx, cy, s * 90 / 100, frame); break;
    case IC_MOON: {
      tekenMaanKlein(g, cx, cy, s);
      int pct = 60 + (int)(40 * sinf(frame * 0.25f));
      tekenSplat(g, cx + s * 0.34f, cy - s * 0.30f, WIT, pct);
      tekenSplat(g, cx + s * 0.34f + 1, cy - s * 0.30f, WIT, pct / 2);
      break;
    }
    case IC_PARTLY:
      tekenZonKlein(g, cx - s * 16 / 100, cy - s * 16 / 100, s * 70 / 100, frame);
      tekenWolkPro(g, cx + s * 0.10f + bob, cy + s * 0.12f, s * 70 / 100, 0, false);
      break;
    case IC_PARTLY_NIGHT:
      tekenMaanKlein(g, cx - s * 14 / 100, cy - s * 14 / 100, s * 70 / 100);
      tekenWolkPro(g, cx + s * 0.10f + bob, cy + s * 0.12f, s * 70 / 100, 0, false);
      break;
    case IC_CLOUD:
      tekenWolkPro(g, cx + bob, cy, sc, 0, false);
      break;
    case IC_FOG:
      tekenWolkPro(g, cx + bob, cy - s * 0.16f, sc, 5, false);
      for (int k = 0; k < 3; k++) {
        float sw = sinf(frame * 0.05f + k * 1.7f) * s * 0.07f;
        float y = cy + s * 0.20f + k * s * 0.11f;
        g->drawWideLine(cx - s * 0.30f + sw, y, cx + s * 0.30f + sw, y, 1.0f, rgb(205, 210, 215));
      }
      break;
    case IC_RAIN:
      tekenWolkPro(g, cx + bob, cy - s * 0.16f, sc, 1, false);
      for (int k = 0; k < 4; k++) {
        float p = fmodf(frame * 0.10f + k * 0.27f, 1.0f);
        float x = cx - s * 0.24f + k * s * 0.16f - p * s * 0.04f;
        float y = cy + s * 0.10f + p * s * 0.40f;
        int pct = (int)(100 * sinf(p * 3.14159f));
        tekenSplat(g, x, y, DRUP, pct);
        tekenSplat(g, x + 0.3f, y - 1.3f, DRUP, pct * 6 / 10);
      }
      break;
    case IC_SNOW:
      tekenWolkPro(g, cx + bob, cy - s * 0.16f, sc, 3, false);
      for (int k = 0; k < 4; k++) {
        float p = fmodf(frame * 0.04f + k * 0.27f, 1.0f);
        float x = cx - s * 0.24f + k * s * 0.16f + sinf(frame * 0.12f + k * 2.0f) * s * 0.04f;
        float y = cy + s * 0.10f + p * s * 0.40f;
        int pct = (int)(100 * sinf(p * 3.14159f));
        tekenSplat(g, x, y, WIT, pct);
        tekenSplat(g, x + 1, y, WIT, pct * 7 / 10);
        tekenSplat(g, x, y + 1, WIT, pct * 7 / 10);
      }
      break;
    case IC_STORM: {
      bool flits = ((int)frame % 50) < 4;
      tekenWolkPro(g, cx + bob, cy - s * 0.16f, sc, 2, flits);
      uint16_t bc = flits ? WIT : rgb(255, 235, 90);
      #define BX(p) (cx + s * (p) / 100)
      #define BY(p) (cy + s * (p) / 100)
      g->fillTriangle(BX(10), BY(6),  BX(-6), BY(28), BX(4),  BY(28), bc);
      g->fillTriangle(BX(4),  BY(22), BX(-4), BY(44), BX(14), BY(20), bc);
      #undef BX
      #undef BY
      break;
    }
  }
}

static void stars(float frame) {
  static const uint8_t SX[9] = {136, 150, 228, 232, 222, 141, 196, 122, 166}, SY[9] = {34, 92, 30, 78, 104, 64, 22, 50, 108};
  for (int k = 0; k < 9; k++) {
    int pct = constrain(55 + (int)(sinf(frame * 0.09f + k * 1.9f) * 40), 10, 100);
    setPx(SX[k], SY[k], blend565(bgPix(SX[k], SY[k]), WIT, pct));
    if (pct > 60) for (int d = -1; d <= 1; d += 2) {
      setPx(SX[k] + d, SY[k], blend565(bgPix(SX[k] + d, SY[k]), WIT, pct / 2)); setPx(SX[k], SY[k] + d, blend565(bgPix(SX[k], SY[k] + d), WIT, pct / 2)); }
  }
}

// Large animated scene on the right half of the "now" page
static void scene(Icon ic, float frame, int intens) {
  lgfx::LovyanGFX* g = cv;
  const int cx = 179, top = 20, ground = 124;
  const int fi = (int)frame;
  float drift = sinf(frame * 0.035f) * 5.0f;
  switch (ic) {
    case IC_SUN:   tekenZonPro(g, cx, 70, 23, frame); return;
    case IC_MOON:  stars(frame); tekenMaanPro(g, cx, 66, 23); return;
    case IC_PARTLY: tekenZonPro(g, cx - 20, 54, 17, frame); tekenWolkPro(g, cx + 6 + drift, 76, 92, 0, false); return;
    case IC_PARTLY_NIGHT: stars(frame); tekenMaanPro(g, cx - 18, 52, 17); tekenWolkPro(g, cx + 6 + drift, 76, 92, 4, false); return;
    case IC_CLOUD: tekenWolkPro(g, cx - 18 - drift, 52, 70, 1, false); tekenWolkPro(g, cx + 4 + drift, 74, 96, 0, false); return;
    case IC_FOG:
      tekenWolkPro(g, cx + drift, 50, 84, 5, false);
      for (int k = 0; k < 4; k++) {
        int y = 72 + k * 10, bw = 94 - k * 6, off = (int)lroundf(sinf(frame * 0.04f + k * 1.3f) * 8.0f);
        for (int l = 0; l < 3; l++) g->fillRoundRect(cx - bw / 2 + off + l * 4, y + l, bw - l * 8, 7 - l * 2, 2, blend565(bgPix(cx, y + 3), rgb(228, 231, 236), 14 + l * 13 + k * 3));
      }
      return;
    default: break;
  }
  bool storm = ic == IC_STORM, snow = ic == IC_SNOW;
  int fase = storm ? stormFase(fi) : 0;
  if (storm && intens < 3) intens = 3;
  int ctype = storm ? 2 : (snow ? 3 : 1);
  const int under = top + 54, fall = ground - under;
  if (storm && fase == 2) { tekenGloed(g, cx, 72, 54, rgb(255, 245, 190), 20); tekenGloed(g, cx + 4, 80, 40, rgb(255, 245, 170), 40); }
  if (!snow) tekenGloed(g, cx, under + 8, 42, rgb(24, 32, 50), 30);            // rain curtain
  tekenWolkPro(g, cx - 20 - drift, top + 26, 66, ctype, fase == 2);
  tekenWolkPro(g, cx + 6 + drift, top + 36, 94, ctype, fase == 2);
  if (!snow) {
    const float slant = 0.22f;
    int n = 10 + intens * 5;
    for (int k = 0; k < n; k++) {
      bool near_ = (k % 3) != 0;
      float v = near_ ? 4.4f + (k % 3) : 2.6f, per = fall + 12.0f, t = fmodf(frame * v + k * 29, per);
      float x0 = cx - 34 + ((k * 53 + 11) % 76) + drift * 0.5f;
      if (t < fall) {
        int len = near_ ? (5 + (k % 3) * 2 + (intens >= 3 ? 3 : 0)) : 4;
        float y0 = under + t; if (y0 + len > ground) len = (int)(ground - y0);
        if (len < 1) continue;
        float xs = x0 - slant * t;
        g->drawWideLine(xs, y0, xs - slant * len, y0 + len, near_ ? 0.7f : 0.6f, blend565(bgPix((int)xs, (int)y0), near_ ? rgb(190, 222, 255) : rgb(150, 190, 235), near_ ? 80 : 38));
      } else if (near_) {
        int rr = (int)(t - fall) + 1, pxg = (int)(x0 - slant * fall), yg = ground + (k % 3) * 2;
        uint16_t rc = blend565(bgPix(pxg, ground), rgb(205, 230, 255), max(8, 75 - rr * 6));
        g->drawEllipse(pxg, yg, rr + 1, max(1, (rr + 1) / 3), rc);
        if (rr < 5) { setPx(pxg - rr, yg - rr, rc); setPx(pxg + rr, yg - rr, rc); }
      }
    }
  } else {
    g->fillEllipse(cx, SCH + 2, 62, 11, rgb(232, 240, 250)); g->fillEllipse(cx, SCH, 54, 7, rgb(247, 251, 255));
    for (int k = 0; k < 26; k++) {
      int lay = k % 3; float per = fall + 6.0f, t = fmodf(frame * (lay + 1) * 0.45f + k * 17, per);
      float x0 = cx - 38 + ((k * 43 + 7) % 78) + drift * 0.5f + sinf(frame * (0.04f + lay * 0.02f) + k) * (3 + lay * 2), y0 = under + t;
      if (lay < 2) { tekenSplat(g, x0, y0, WIT, lay ? 85 : 60); if (lay) tekenSplat(g, x0 + 1, y0, WIT, 85); continue; }
      int xi = (int)lroundf(x0), yi = (int)lroundf(y0); uint16_t sc = blend565(bgPix(xi, yi), WIT, 96);
      if (k % 2 == 0) { g->drawFastHLine(xi - 3, yi, 7, sc); g->drawFastVLine(xi, yi - 3, 7, sc); g->drawLine(xi - 2, yi - 2, xi + 2, yi + 2, sc); g->drawLine(xi - 2, yi + 2, xi + 2, yi - 2, sc); }
      else g->fillCircle(xi, yi, 2, sc);
    }
  }
  if (storm && fase >= 1) tekenBliksem(g, cx, under - 4, ground - 2, fi / 100, fase);
}

// ---------------------------------------------------------------- header: title, voice, battery, clock
static const uint16_t SOFT = 0xCEBC;                                            // light blue-grey for labels
static void header(const char* title, const View& v) {
  struct tm t; char b[8] = "--:--";
  if (localNow(t)) snprintf(b, sizeof(b), "%02d:%02d", t.tm_hour, t.tm_min);
  int x = 236 - txtSh(b, 236, 3, F12, WIT, 2) - 7;
  if (!v.usb) {                                                                // battery
    uint16_t c = v.batt <= 15 ? rgb(255, 80, 70) : WIT;
    x -= 17; cv->drawRoundRect(x, 5, 15, 9, 2, c); cv->fillRect(x + 15, 8, 2, 3, c);
    int w = 11 * v.batt / 100; cv->fillRect(x + 2, 7, max(1, w), 5, c);
    x -= 5;
  }
  if (v.updateFailed) { cv->fillCircle(x - 3, 9, 3, rgb(255, 80, 70)); x -= 11; }
  if (v.speak == SPK_ON) {                                                     // voice: bars that follow the sound
    for (int k = 0; k < 5; k++) { float s = 0.35f + 0.65f * fabsf(sinf(v.ms * 0.011f + k * 1.7f)); int h = 2 + (int)(11 * v.level * s); cv->fillRect(x - 19 + k * 4, 9 - h / 2, 3, h, rgb(120, 220, 255)); }
    x -= 25;
  } else if (v.speak == SPK_LOADING) {
    for (int k = 0; k < 3; k++) cv->fillCircle(x - 14 + k * 7, 9, 2, blend565(gradLUT[9], rgb(120, 220, 255), 30 + (int)(70 * (0.5f + 0.5f * sinf(v.ms * 0.008f - k * 0.9f)))));
    x -= 22;
  }
  char s[64]; snprintf(s, sizeof(s), "%s", title);                             // shorten a long place name, whole letters at a time
  if (5 + textW(s, F12) > x - 4) {
    int n = strlen(s);
    do { do n--; while (n > 1 && (s[n] & 0xC0) == 0x80); strcpy(s + n, "."); } while (n > 1 && 5 + textW(s, F12) > x - 4);
  }
  txtSh(s, 5, 3, F12, WIT);
}

static void glass(int x, int y, int w, int h, uint16_t accent) {
  uint16_t c = blend565(gradLUT[constrain(y + h / 2, 0, SCH - 1)], 0x0000, 42);
  cv->fillRoundRect(x, y, w, h, 6, c); cv->drawRoundRect(x, y, w, h, 6, blend565(c, WIT, 20));
  cv->fillRoundRect(x + w / 2 - 11, y + 1, 22, 2, 1, accent);
}
static uint16_t wrnCol(int l) { return l >= 3 ? rgb(240, 60, 60) : (l == 2 ? rgb(255, 135, 40) : rgb(255, 200, 40)); }

// ---------------------------------------------------------------- page: now
static void pageNow(const View& v) {
  const Nu& n = wx.nu;
  scene(wmoIcon(n.code, n.isDay), v.ms / 60.0f, regenIntensiteit(n.code));
  header(cfg.place.length() ? cfg.place.c_str() : FW_NAME, v);
  char b[16]; snprintf(b, sizeof(b), "%ld", lroundf(n.temp));
  int w = txtSh(b, 3, 20, F56, WIT);
  ring(3 + w + 9, 35, 6, 2, WIT);
  txtDeg(T(T_FEELS), n.feels, 6, 77, F12, rgb(215, 225, 240));
  if (wx.dagN > 0) { int x = 6 + txtDeg(T(T_MAXT), wx.dag[0].tmax, 6, 93, F12, rgb(255, 186, 110)); txtDeg(T(T_MINT), wx.dag[0].tmin, x + 10, 93, F12, rgb(160, 208, 255)); }
  const char* o = wmoTekst(n.code);
  bool big = textW(o, F18) <= 150;
  txtSh(o, 5, big ? 112 : 115, big ? F18 : F12, WIT);
  if (wx.wrnMax > 0) {                                                         // something is coming: see the warnings page
    cv->fillRoundRect(218, 113, 18, 18, 5, wrnCol(wx.wrnMax)); txt("!", 227, 115, F12, rgb(30, 20, 10), 1);
  }
}

// ---------------------------------------------------------------- page: details
static void tile(int i, const char* label, const char* val, const char* sub, uint16_t accent, int valDx = 0) {
  int x = 4 + (i % 3) * 79, y = 21 + (i / 3) * 57;
  glass(x, y, 74, 53, accent);
  txtFit(label, x + 37, y + 6, 72, F9, SOFT);
  txt(val, x + 37 + valDx, y + 18, F18, WIT, 1);
  txtFit(sub, x + 37, y + 40, 72, F9, rgb(215, 224, 238));
}
static void pageDetail(const View& v) {
  header(T(T_DETAILS), v);
  const Nu& n = wx.nu; char a[16], s[24];
  const uint16_t TEAL = rgb(110, 220, 200);
  snprintf(a, sizeof(a), "%ld", lroundf(n.wind)); if (lang == L_ZH) snprintf(s, sizeof(s), "%s %d%s", kompas(n.windDir), beaufort(n.wind), T(T_BFT)); else snprintf(s, sizeof(s), "%s  %s %d", kompas(n.windDir), T(T_BFT), beaufort(n.wind));
  tile(0, T(T_WIND), a, s, TEAL, -12);
  {                                                                            // arrow: where the wind blows to
    const int cx = 63, cy = 48, r = 8; float q = (n.windDir + 180) * 0.0174533f, vx = sinf(q), vy = -cosf(q);
    cv->drawCircle(cx, cy, r + 2, blend565(gradLUT[cy], WIT, 30));
    float hx = cx + vx * 2, hy = cy + vy * 2;
    cv->drawWideLine(cx - vx * 7, cy - vy * 7, hx, hy, 1.3f, TEAL);
    cv->fillTriangle(cx + vx * r, cy + vy * r, hx - vy * 4, hy + vx * 4, hx + vy * 4, hy - vx * 4, TEAL);
  }
  snprintf(a, sizeof(a), "%d%%", n.hum);
  tile(1, T(T_HUMID), a, n.hum < 40 ? T(T_H_DRY) : (n.hum <= 70 ? T(T_H_OK) : T(T_H_WET)), rgb(110, 175, 255));
  snprintf(a, sizeof(a), "%ld", lroundf(n.press));
  tile(2, T(T_BARO), a, wx.drukTrend >= 1 ? T(T_P_UP) : (wx.drukTrend <= -1 ? T(T_P_DOWN) : T(T_P_SAME)), rgb(190, 150, 255));
  snprintf(a, sizeof(a), "%ld", lroundf(wx.uvMax));
  tile(3, T(T_UVMAX), a, wx.uvMax < 3 ? T(T_UV0) : (wx.uvMax < 6 ? T(T_UV1) : (wx.uvMax < 8 ? T(T_UV2) : (wx.uvMax < 11 ? T(T_UV3) : T(T_UV4)))), rgb(255, 190, 80));
  snprintf(a, sizeof(a), "%.1f", wx.regenVandaag);
  tile(4, T(T_RAINTDY), a, "mm", rgb(90, 165, 255));
  glass(162, 78, 74, 53, rgb(255, 170, 90));
  txt(T(T_SUN), 199, 84, F9, SOFT, 1);
  for (int k = 0; k < 2; k++) {
    int y = 97 + k * 16; uint16_t c = k ? rgb(255, 140, 100) : rgb(255, 205, 90);
    if (k) cv->fillTriangle(172, y + 3, 182, y + 3, 177, y + 9, c); else cv->fillTriangle(172, y + 9, 182, y + 9, 177, y + 3, c);
    txt(k ? wx.zononder : wx.zonop, 188, y, F12, WIT);
  }
}

// ---------------------------------------------------------------- page: rain next 2 hours
static void pageRain(const View& v) {
  header(T(T_RAINFC), v);
  struct tm t; int nowMin = localNow(t) ? t.tm_hour * 60 + t.tm_min : 0;
  glass(4, 43, 232, 88, rgb(110, 175, 255));
  if (wx.rrN < 4) { txtFit(T(T_NORAIN_D), 120, 78, 220, F18, WIT); return; }
  bool wet; int i0; const char* hl = rainHeadline(nowMin, wet, i0);
  txtSh(hl, 120, 21, F18, wet ? rgb(150, 200, 255) : rgb(150, 235, 160), 1);
  const int YB = 114; int n = min(wx.rrN - i0, 9), bw = 222 / max(n, 1);
  for (int k = 0; k < n; k++) {
    float mm = wx.rrMmh[i0 + k]; int x = 9 + k * bw;
    int h = mm < 0.1f ? 2 : max(4, (int)(sqrtf(min(mm, 8.0f) / 8.0f) * 54));
    uint16_t c = mm < 0.1f ? rgb(90, 105, 130) : (mm < 0.5f ? rgb(150, 200, 255) : (mm < 2.5f ? rgb(90, 160, 255) : (mm < 5.0f ? rgb(60, 110, 235) : rgb(190, 90, 255))));
    cv->fillRoundRect(x + 1, YB - h, bw - 3, h, 2, c);
    if (mm >= 0.1f) { char b[10]; snprintf(b, sizeof(b), mm < 9.95f ? "%.1f" : "%.0f", mm); txt(b, x + bw / 2, YB - h - 11, F9, rgb(225, 235, 250), 1); }
    if (k % 2 == 0) { char b[16]; if (k) snprintf(b, sizeof(b), "%02d:%02d", wx.rrMin[i0 + k] / 60, wx.rrMin[i0 + k] % 60); else snprintf(b, sizeof(b), "%s", T(T_NOWLC)); txt(b, x + bw / 2, YB + 4, F9, SOFT, 1); }
  }
  txt("mm/h", 230, 48, F9, SOFT, 2);
}

// ---------------------------------------------------------------- page: warnings (only shown when there are any)
static void pageWarn(const View& v) {
  header(T(T_WARN), v);
  for (int k = 0; k < wx.wrnN && k < 4; k++) {
    int y = 22 + k * 23; uint16_t c = wrnCol(wx.wrnLvl[k]);
    uint16_t bg = blend565(gradLUT[y + 10], 0x0000, 42);
    cv->fillRoundRect(4, y, 232, 21, 5, bg); cv->fillRoundRect(4, y, 6, 21, 3, c);
    txt(wx.wrnTxt[k], 17, y + 4, F12, WIT);
  }
  if (!wx.wrnN) txt(T(T_WARN_NO), 120, 60, F12, WIT, 1);
  txt(T(T_WARN_OWN), 120, 121, F9, rgb(200, 210, 225), 1);
}

// ---------------------------------------------------------------- page: next 24 hours
static void pageHours(const View& v) {
  header(T(T_H24), v);
  int n = wx.uurN; if (n < 2) { txt(T(T_NODATA), 120, 60, F18, WIT, 1); return; }
  const int X0 = 14, X1 = 228, YT = 62, YB = 92, YR = 118;
  float lo = 999, hi = -999; for (int i = 0; i < n; i++) { lo = min(lo, wx.uur[i].t); hi = max(hi, wx.uur[i].t); }
  lo = floorf(lo) - 0.5f; hi = ceilf(hi) + 0.5f; if (hi - lo < 4) hi = lo + 4;
  int sr = atoi(wx.zonop) * 60 + atoi(wx.zonop + 3), ss = atoi(wx.zononder) * 60 + atoi(wx.zononder + 3);
  auto night = [&](int i) { int m = wx.uur[constrain(i, 0, n - 1)].h * 60 + 30; return m < sr || m >= ss; };
  float dx = (X1 - X0) / (float)(n - 1);
  auto yT = [&](float t) { return YB - (t - lo) / (hi - lo) * (YB - YT); };
  auto tAt = [&](float f) { int i = min((int)f, n - 2); float u = f - i, p0 = wx.uur[max(i - 1, 0)].t, p1 = wx.uur[i].t, p2 = wx.uur[i + 1].t, p3 = wx.uur[min(i + 2, n - 1)].t;
    return 0.5f * (2 * p1 + (p2 - p0) * u + (2 * p0 - 5 * p1 + 4 * p2 - p3) * u * u + (3 * p1 - p0 - 3 * p2 + p3) * u * u * u); };   // smooth curve
  const uint16_t LK = rgb(255, 176, 80);
  for (int x = X0 - 6; x <= X1 + 6; x++) {                                     // night shade and fill under the curve
    float f = constrain((x - X0) / dx, 0.0f, (float)(n - 1)); bool nt = night((int)(f + 0.5f));
    int yc = (int)yT(tAt(f));
    for (int y = 20; y < YR; y++) {
      uint16_t c = bgPix(x, y); bool ch = false;
      if (nt) { c = blend565(c, 0x0000, 30); ch = true; }
      if (x >= X0 && x <= X1 && y > yc && y < YB + 2) { c = blend565(c, LK, 8 + 26 * (YB + 2 - y) / (YB - YT)); ch = true; }
      if (ch) setPx(x, y, c);
    }
  }
  for (int i = 0; i < n; i++) {                                                // rain chance
    int h = (wx.uur[i].pop * 20 + 50) / 100; if (!h) continue; int x = X0 + (int)(i * dx);
    cv->fillRect(x - 3, YR - h, 6, h, blend565(gradLUT[YR - 5], rgb(90, 165, 255), 45 + wx.uur[i].pop * 55 / 100));
  }
  cv->drawFastHLine(X0 - 6, YR, X1 - X0 + 13, blend565(gradLUT[YR], WIT, 30));
  float py = yT(tAt(0));
  for (int x = X0 + 2; x <= X1; x += 2) { float y = yT(tAt((x - X0) / dx)); cv->drawWideLine(x - 2, py, x, y, 1.2f, LK); py = y; }
  for (int i = 0; i < n; i += 3) {
    int x = X0 + (int)(i * dx), y = (int)yT(wx.uur[i].t);
    cv->fillCircle(x, y, 3, i ? LK : WIT); if (i) cv->fillCircle(x, y, 1, WIT);
    txtDeg("", wx.uur[i].t, x, y - 15, F9, WIT, 1);
    tekenIcoonAnim(cv, constrain(x, 12, SCW - 13), 31, 24, wmoIcon(wx.uur[i].code, !night(i)), v.ms / 60.0f + i * 7);
    char b[6]; snprintf(b, sizeof(b), "%02d", wx.uur[i].h); txt(b, x, YR + 5, F9, SOFT, 1);
  }
}

// ---------------------------------------------------------------- pages: 14 days, a week at a time
static void pageWeek(const View& v, int from) {
  header(T(from ? T_WEEK2 : T_WEEK1), v);
  for (int k = 0; k < 7 && from + k < wx.dagN; k++) {
    const Dag& d = wx.dag[from + k]; int x = 1 + k * 34, cx = x + 17;
    if (k % 2 == 0) cv->fillRoundRect(x + 1, 20, 32, 113, 6, blend565(gradLUT[70], 0x0000, 24));
    bool today = from + k == 0, we = d.wday == 0 || d.wday == 6;
    txtFit(today ? T(T_TODAY) : dagKort(d.wday), cx, 23, 33, F12, we && !today ? rgb(255, 214, 140) : WIT);
    char b[8]; snprintf(b, sizeof(b), "%d", d.mday); txt(b, cx, 38, F9, SOFT, 1);
    tekenIcoonAnim(cv, cx, 61, 28, wmoIcon(d.code, true), v.ms / 60.0f + k * 7);
    txtDeg("", d.tmax, cx - 2, 79, F12, rgb(255, 184, 100), 1);
    txtDeg("", d.tmin, cx - 2, 95, F12, rgb(165, 210, 255), 1);
    cv->fillRoundRect(cx - 12, 112, 24, 4, 1, blend565(gradLUT[113], 0x0000, 45));
    if (d.pop > 3) cv->fillRoundRect(cx - 12, 112, max(2, 24 * d.pop / 100), 4, 1, rgb(90, 165, 255));
    snprintf(b, sizeof(b), "%d%%", d.pop); txt(b, cx, 119, F9, d.pop >= 50 ? rgb(150, 205, 255) : SOFT, 1);
  }
}

// ---------------------------------------------------------------- page: burn advice, with a simulated fire
static const int FW = SCW / 2, FH = 88, FY = SCH - FH, FUEL = FH - 9;
static uint8_t heat[FH][FW], fireA[256], bedJ[256];
static uint16_t fireCol[256];
static float envF[FW];
static uint32_t rng = 2463534242u;
static inline uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static void fireInit() {
  static const uint8_t st[7][4] = {{0, 0, 0, 0}, {40, 70, 4, 0}, {90, 185, 22, 0}, {140, 250, 85, 5}, {190, 255, 165, 28}, {230, 255, 225, 110}, {255, 255, 250, 205}};
  for (int h = 0; h < 256; h++) {
    int k = 0; while (k < 5 && h > st[k + 1][0]) k++;
    int f = (h - st[k][0]) * 256 / (st[k + 1][0] - st[k][0]);
    auto m = [&](int c) { return st[k][c] + ((st[k + 1][c] - st[k][c]) * f) / 256; };
    fireCol[h] = rgb(m(1), m(2), m(3));
    float t = constrain((h - 6) / 60.0f, 0.0f, 1.0f); fireA[h] = (uint8_t)(t * t * (3 - 2 * t) * 100);
  }
  for (int x = 0; x < FW; x++) { float d = (x - FW / 2) / 38.0f; envF[x] = 0.12f + 0.88f * expf(-d * d); }
  for (int i = 0; i < 256; i++) bedJ[i] = rnd() & 31;
}
static void fire(uint32_t ms) {
  static float I = 0.6f; static uint32_t lastStep = 0;
  float t = ms * 0.001f, goal = wx.stookNu == 1 ? 1.0f : (wx.stookNu == 2 ? 0.66f : 0.42f);
  if (ms - lastStep >= 30) {                                                   // simulation at a fixed pace
    lastStep = ms; I += (goal - I) * 0.05f;
    static int8_t cool[FW];
    for (int x = 0; x < FW; x++) {
      float n = 0.5f * sinf(x * 0.41f + t * 2.7f) + 0.35f * sinf(x * 1.1f - t * 4.1f) + 0.4f * sinf(x * 0.17f + t * 1.3f) + 0.25f * sinf(x * 2.2f + t * 6.0f);
      uint8_t f = (uint8_t)constrain(envF[x] * (232.0f + 23.0f * n) * I + (rnd() & 15) * I, 0.0f, 255.0f);
      for (int y = FUEL; y < FH; y++) heat[y][x] = f;
      cool[x] = max(1, (int)(1.8f + 1.5f * sinf(x * 0.28f - t * 1.9f) + 1.1f * sinf(x * 0.62f + t * 2.6f) + (1.0f - envF[x]) * 4.6f));
    }
    for (int y = 0; y < FUEL; y++) {
      int sway = (int)lroundf(sinf(t * 1.9f + y * 0.23f));
      for (int x = 0; x < FW; x++) {
        int xs = constrain(x + sway + (int)(rnd() % 3) - 1, 0, FW - 1);
        int v = ((heat[y + 1][xs] * 3 + heat[y + 2][x]) >> 2) - cool[x] - (int)(rnd() % 3);
        heat[y][x] = v < 0 ? 0 : v;
      }
    }
  }
  float flik = 0.85f + 0.15f * sinf(t * 7.0f);
  for (int ly = 0; ly < FH; ly++) {
    int y = FY + ly, tint = (int)(34.0f * I * flik * (ly * ly) / (float)(FH * FH));
    for (int x = 0; x < SCW; x++) {
      int hx = x >> 1, h = heat[ly][hx]; if (x & 1) h = (h + heat[ly][min(hx + 1, FW - 1)]) >> 1;
      uint16_t c = bgPix(x, y);
      if (tint > 0) c = blend565(c, rgb(200, 75, 10), tint * (int)(envF[hx] * 100) / 100);
      if (h > 6) c = blend565(c, fireCol[h], fireA[h]);
      setPx(x, y, c);
    }
  }
  for (int k = 0; k < 10; k++) {                                               // sparks
    float p = fmodf(t * (0.35f + (k % 4) * 0.08f) + k * 0.37f, 1.0f); if (I < 0.5f && k > 3) break;
    int x = SCW / 2 + ((k * 37) % 90) - 45 + (int)(sinf(t * 4 + k) * 4), y = SCH - 12 - (int)(p * (FH - 14));
    setPx(x, y, blend565(getPx(x, y), rgb(255, 200, 80), (int)(100 * (1 - p))));
  }
  float glow = 0.45f + 0.55f * max(I, 0.5f + 0.2f * sinf(t * 2.4f));            // ember bed and logs
  for (int y = SCH - 7; y < SCH; y++) for (int x = 0; x < SCW; x++) {
    float nz = 0.5f + 0.5f * sinf((x >> 1) * 0.74f + t * 2.0f) * sinf((x >> 1) * 0.22f - t * 1.1f);
    setPx(x, y, blend565(bgPix(x, y), fireCol[constrain((int)((70 + 110 * nz) * glow) + bedJ[(x * 7 + y * 13) & 255] - 16, 0, 255)], 85));
  }
  auto log_ = [&](int x0, int y0, int x1, int y1, float r, uint16_t c) {
    cv->drawWideLine(x0, y0, x1, y1, r, c); cv->drawLine(x0, y0 - (int)r + 1, x1, y1 - (int)r + 1, blend565(c, rgb(255, 120, 30), (int)(I * 70)));
    cv->fillCircle(x1, y1, (int)r - 1, blend565(c, rgb(150, 100, 60), 45)); };
  log_(22, SCH - 4, 134, SCH - 7, 3.5f, rgb(40, 24, 13)); log_(106, SCH - 4, 218, SCH - 6, 3.5f, rgb(36, 21, 11)); log_(72, SCH - 9, 168, SCH - 10, 3.0f, rgb(52, 31, 16));
}
static uint16_t burnCol(int c) { return c == 1 ? rgb(245, 205, 40) : (c == 2 ? rgb(255, 140, 30) : (c == 3 ? rgb(230, 55, 45) : rgb(120, 125, 140))); }

static void pageBurn(const View& v) {
  fire(v.ms);
  header(T(T_BURN), v);
  uint16_t k1 = burnCol(wx.stookNu); const int bx = 27, by = 46;
  cv->fillCircle(bx, by, 23, blend565(k1, 0x0000, 70)); cv->fillCircle(bx, by, 20, k1); cv->drawCircle(bx, by, 20, blend565(k1, WIT, 40));
  const uint16_t DK = rgb(48, 24, 10), LT = rgb(255, 238, 190);
  cv->fillCircle(bx, by + 6, 8, DK); cv->fillTriangle(bx - 7, by + 3, bx + 7, by + 3, bx + 1, by - 13, DK);
  cv->fillCircle(bx, by + 8, 4, LT); cv->fillTriangle(bx - 4, by + 7, bx + 4, by + 7, bx, by - 2, LT);
  if (wx.stookNu == 3) { cv->drawWideLine(bx - 14, by - 14, bx + 14, by + 14, 3.2f, rgb(60, 10, 8)); cv->drawWideLine(bx - 14, by - 14, bx + 14, by + 14, 1.7f, WIT); }
  txtSh(wx.stookNu == 0 ? T(T_B_NONE) : (wx.stookNu == 3 ? T(T_B_NO) : (wx.stookNu == 2 ? T(T_B_RATHER) : T(T_B_OK))), 57, 20, F18, blend565(k1, WIT, 30));
  txtSh(wx.stookRegel1, 57, 42, F12, rgb(238, 230, 244)); txtSh(wx.stookRegel2, 57, 57, F12, rgb(215, 205, 225));
  struct tm t; bool ok = localNow(t);
  for (int k = 0; k < 4; k++) {                                                // advice per 6 hours, the flames shine through
    const int x = 4 + k * 59, y = 79, w = 55, h = 32; uint16_t c = burnCol(wx.blokCode[k]), dark = rgb(14, 7, 9);
    for (int yy = 0; yy < h; yy++) for (int xx = 0; xx < w; xx++) {
      int ex = min(xx, w - 1 - xx), ey = min(yy, h - 1 - yy); if (ex + ey < 3) continue;
      uint16_t q = blend565(getPx(x + xx, y + yy), dark, 66); if (!ex || !ey || ex + ey == 3) q = blend565(q, WIT, 25);
      setPx(x + xx, y + yy, q); }
    cv->fillRoundRect(x + w / 2 - 11, y + 1, 22, 2, 1, c);
    int part = wx.blokStart[k] == 4 ? 0 : (wx.blokStart[k] == 10 ? 1 : (wx.blokStart[k] == 16 ? 2 : 3));
    char b[48];
    if (k == 0) snprintf(b, sizeof(b), "%s", T(T_NOWUC));
    else if (wx.blokOff[k] > 0 && ok) snprintf(b, sizeof(b), lang == L_ZH ? "%s%s" : "%s %s", dagKort(t.tm_wday + wx.blokOff[k]), T(T_PS0 + part));
    else snprintf(b, sizeof(b), "%s", T(T_PD0 + part));
    txtFit(b, x + w / 2, y + 5, 54, F9, rgb(225, 218, 238));
    if (!wx.blokCode[k]) { txt("--", x + w / 2, y + 16, F12, WIT, 1); continue; }
    cv->fillCircle(x + 9, y + 23, 4, c); if (lang == L_ZH) snprintf(b, sizeof(b), "%d%s", wx.blokBft[k], T(T_BFT)); else snprintf(b, sizeof(b), "%s %d", T(T_BFT), wx.blokBft[k]); txt(b, x + 16, y + 17, F12, WIT);
  }
}

// ---------------------------------------------------------------- public
void drawInit(Cv* c) {
  cv = c; fb = (uint16_t*)c->getBuffer();
#ifdef HOST_RENDER
  bgBuf = (uint16_t*)malloc(SCW * SCH * 2);
#else
  bgBuf = (uint16_t*)ps_malloc(SCW * SCH * 2);
#endif
  fireInit();
}

void drawPage(const View& v) {
  DataLock lk;
  if (!hasData()) { drawSplash(v.toast ? v.toast : v.status, v.ms); return; }
  if (v.page == P_BURN) setGradient(36, 17, 20, 9, 4, 6); else themeFor(wmoIcon(wx.nu.code, wx.nu.isDay));
  clearBg();
  switch (v.page) {
    case P_DETAIL: pageDetail(v); break;
    case P_RAIN:   pageRain(v); break;
    case P_WARN:   pageWarn(v); break;
    case P_HOURS:  pageHours(v); break;
    case P_WEEK1:  pageWeek(v, 0); break;
    case P_WEEK2:  pageWeek(v, 7); break;
    case P_BURN:   pageBurn(v); break;
    default:       pageNow(v); break;
  }
  if (v.toast) {
    int w = textW(v.toast, F12) + 20;
    cv->fillRoundRect(120 - w / 2, 108, w, 22, 8, rgb(12, 18, 32)); cv->drawRoundRect(120 - w / 2, 108, w, 22, 8, rgb(120, 220, 255)); txt(v.toast, 120, 113, F12, WIT, 1);
  }
}

void drawSplash(const char* msg, uint32_t ms) {
  setGradient(66, 122, 185, 24, 54, 106); clearBg();
  float f = ms / 60.0f;
  tekenZonPro(cv, 104, 42, 15, f); tekenWolkPro(cv, 126 + sinf(f * 0.05f) * 3, 54, 70, 0, false);
  txtSh(FW_NAME, 120, 80, F18, WIT, 1);
  txtSh(msg, 120, 106, F12, rgb(215, 230, 250), 1);
}

void drawPortal(const char* ap, const char* code, const char* reason) {
  setGradient(10, 25, 60, 2, 6, 20); clearBg();
  char q[120]; snprintf(q, sizeof(q), "WIFI:T:WPA;S:%s;P:%s;;", ap, code);
  cv->fillRoundRect(3, 13, 109, 109, 5, WIT); cv->qrcode(q, 14, 24, 87, 3, false);
  const uint16_t YE = rgb(255, 215, 90), LI = rgb(200, 215, 235);
  txt(T(T_SU_SCAN), 118, 5, F12, WIT);
  txt(T(T_SU_JOIN), 118, 22, F9, LI); txt(ap, 118, 34, F9, YE);
  txt(T(T_SU_PASS), 118, 48, F9, LI); txt(code, 118, 59, strlen(code) > 12 ? F9 : F12, YE);
  txt(T(T_SU_OPEN), 118, 81, F12, WIT); txt("192.168.4.1", 118, 97, F12, YE);
  txt(reason, 118, 119, F9, rgb(255, 175, 155));
}
#ifdef HOST_RENDER
void chkFit(const char* s, int px, int maxW) { int w = textW(s, px == 12 ? F12 : F18); if (w > maxW) printf("TOO WIDE %s: '%s' %d > %d\n", LANG_CODE[lang], s, w, maxW); }
#endif
