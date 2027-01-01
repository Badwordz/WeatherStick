// WeatherStick - reads the weather report aloud. Every sentence is fetched as MP3 from the free Google text-to-speech
// service, decoded into PSRAM and played through the StickS3 speaker. The next sentence loads while the current one plays.
#include "net.h"
#include "draw.h"
#include <M5Unified.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#include "src/minimp3.h"

static Chunk q[CHUNK_MAX];
static struct { int16_t* pcm; int n, hz; } clip[CHUNK_MAX];
static int qN = 0, cur = -1;
static volatile int ready = 0;                         // number of decoded clips
static volatile bool busy = false, req = false, cancel = false, failed = false, allIn = false;
static uint8_t st = SPK_OFF, voice = 0;                 // voice: language of the report that is being read
static bool again = false, showErr = false;
static uint32_t clipT0 = 0, offAt = 0;

bool speechWanted() { return req; }
uint8_t speechState() { return st; }
int speechPage() { return st == SPK_ON && cur >= 0 ? q[cur].page : -1; }
bool speechQuiet() { return st == SPK_OFF && !busy && !req; }
const char* speechError() { if (!showErr) return nullptr; showErr = false; return netUp() ? T(T_ST_VOICE) : T(T_ST_NONET); }

float speechLevel() {
  if (st != SPK_ON || cur < 0) return 0;
  int p = (int)((uint64_t)(millis() - clipT0) * clip[cur].hz / 1000), n = 600; float s = 0;
  if (p + n > clip[cur].n) return 0;
  for (int i = 0; i < n; i += 4) { float v = clip[cur].pcm[p + i] / 32768.0f; s += v * v; }
  return min(1.0f, sqrtf(s / (n / 4)) * 2.6f);
}

static void freeClips() { for (auto& c : clip) { if (c.pcm) heap_caps_free(c.pcm); c.pcm = nullptr; c.n = 0; } }
static void stopNow() { M5.Speaker.stop(); st = SPK_OFF; cur = -1; cancel = true; req = false; offAt = millis(); }

void speechToggle() {
  if (st != SPK_OFF) { stopNow(); again = false; return; }
  again = true;
}

void speechLoop() {
  if (st == SPK_OFF) {
    if (busy || millis() - offAt < 250) return;        // the last download or buffer is still in use
    if (!again) { if (offAt) { offAt = 0; freeClips(); M5.Speaker.end(); } return; }
    again = false; freeClips();
    { DataLock lk; qN = buildReport(q); voice = lang; }
    ready = 0; cur = -1; cancel = failed = allIn = false; st = SPK_LOADING; req = true;
    return;
  }
  if (cur >= 0 && M5.Speaker.isPlaying(0)) return;
  if (cur + 1 < ready) {                               // next sentence
    cur++; st = SPK_ON;
    if (!M5.Speaker.isRunning()) { M5.Mic.end(); M5.Speaker.begin(); }
    static const uint8_t VOL_USB[3] = {125, 195, 235}, VOL_BATT[3] = {115, 170, 190};      // M5Stack advises to stay below 75% on battery: louder can reboot the device
    M5.Speaker.setVolume((onUsb ? VOL_USB : VOL_BATT)[cfg.volume % 3]);
    M5.Speaker.playRaw(clip[cur].pcm, clip[cur].n, clip[cur].hz, false, 1, 0);
    clipT0 = millis();
  } else if (allIn || failed) {
    if (failed) showErr = true;
    stopNow();
  } else if (cur >= 0) st = SPK_LOADING;               // slow network: wait for the next sentence
}

static String enc(const char* s) { String o; char b[4]; for (; *s; s++) { uint8_t c = *s; if (isalnum(c)) o += (char)c; else { snprintf(b, sizeof(b), "%%%02X", c); o += b; } } return o; }

static bool decode(const uint8_t* mp3, int len, int k) {
  static mp3dec_t dec; static int16_t frame[MINIMP3_MAX_SAMPLES_PER_FRAME];
  mp3dec_init(&dec);
  const int cap = 24000 * 16;                          // 16 seconds
  int16_t* out = (int16_t*)heap_caps_malloc(cap * 2, MALLOC_CAP_SPIRAM);
  if (!out) return false;
  int n = 0, hz = 24000;
  while (len > 0 && !cancel) {
    mp3dec_frame_info_t inf; int s = mp3dec_decode_frame(&dec, mp3, len, frame, &inf);
    if (!inf.frame_bytes) break;
    mp3 += inf.frame_bytes; len -= inf.frame_bytes;
    if (!s) continue;
    hz = inf.hz; if (n + s > cap) break;
    for (int i = 0; i < s; i++) out[n++] = frame[i * inf.channels];
  }
  int a = 0, b = n;                                    // trim the silence at both ends
  while (a < n && abs(out[a]) < 250) a++;
  while (b > a && abs(out[b - 1]) < 250) b--;
  a = max(0, a - hz / 50); b = min(n, b + hz / 8);
  if (b - a < hz / 10) { heap_caps_free(out); return false; }
  // Louder without higher current peaks: take out the low tones that this small speaker cannot play anyway,
  // bring the average level up and round off the peaks.
  const float c = expf(-6.2832f * 230 / hz); float y = 0, px = out[a], sum = 0; int cnt = 0;
  for (int i = a; i < b; i++) { float x = out[i]; y = c * (y + x - px); px = x; out[i - a] = (int16_t)constrain(y, -32767.0f, 32767.0f); if (fabsf(y) > 600) { sum += y * y; cnt++; } }
  float rms = cnt ? sqrtf(sum / cnt) / 32768 : 0.1f, g = constrain(0.30f / rms, 1.0f, 8.0f) / 32768;
  for (int i = 0; i < b - a; i++) { float v = out[i] * g, m = fabsf(v); if (m > 0.5f) { m = 0.5f + 0.38f * tanhf((m - 0.5f) / 0.38f); v = v < 0 ? -m : m; } out[i] = (int16_t)(v * 32767); }
  clip[k].pcm = out; clip[k].n = b - a; clip[k].hz = hz;
  return true;
}

void speechFetch() {
  busy = true; req = false;
  const size_t MAXB = 160000; size_t len;
  uint8_t* buf = (uint8_t*)heap_caps_malloc(MAXB, MALLOC_CAP_SPIRAM);
  bool ok = buf && netUp();
  for (int k = 0; ok && k < qN && !cancel; k++) {
    String url = String("https://translate.google.com/translate_tts?ie=UTF-8&client=tw-ob&tl=") + LANG_VOICE[voice] + "&q=" + enc(q[k].txt);
    uint32_t t = millis(); bool got = false;
    for (int i = 0; i < 2 && !got && !cancel; i++) got = httpGet(url, buf, MAXB, len) && decode(buf, len, k);
    if (cancel) break;
    Serial.printf("Voice %d/%d: %s, %u bytes, %.1f s of sound in %lu ms\n", k + 1, qN, got ? "ok" : "FAILED", (unsigned)len, got ? clip[k].n / (float)clip[k].hz : 0, (unsigned long)(millis() - t));
    if (got) ready = k + 1; else ok = false;
  }
  if (buf) heap_caps_free(buf);
  if (!cancel) { if (ok) allIn = true; else failed = true; }
  busy = false;
}
