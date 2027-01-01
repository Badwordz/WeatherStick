/* WeatherStick - animated weather station with a voice for the M5Stack StickS3
   Port of WeatherStation (ESP32 Cheap Yellow Display). Weather data: Open-Meteo (free, no key).

   Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled, Flash 8MB, Partition: 8M with spiffs, PSRAM: OPI
   Libraries: M5Unified, M5GFX, ArduinoJson 7

   Blue button: read the weather report aloud, press again to stop. Hold 3 s: setup.
   Side button: next page. Hold: previous page.
   On USB the screen stays on. On battery it sleeps after 30 seconds; movement or a button wakes it.
   MIT License                                                                                        */
#include "hw.h"
#include "net.h"
#include "draw.h"
#include <WiFi.h>
#include <esp_sleep.h>
#include <driver/rtc_io.h>
#include <esp_system.h>

static const uint32_t SCREEN_MS = 30000;                       // screen time on battery
static const uint32_t DWELL[P_COUNT] = {20000, 12000, 12000, 10000, 12000, 12000, 10000, 15000};

RTC_DATA_ATTR Weather wx;
RTC_DATA_ATTR static uint8_t rot = 1;
RTC_DATA_ATTR static bool imuOk = false;
Cfg cfg;
SemaphoreHandle_t dataMutex;
static M5Canvas canvas(&M5.Display);
static View v;
static uint32_t lastActive = 0, pageAt = 0, holdAuto = 0, toastAt = 0;
static bool swallow = true;                                    // the press that woke the stick is not a command
static char toast[64];

// ---------------------------------------------------------------- small log of what happens on battery, read over USB with 'd'
// Survives sleep and restarts, so a voltage dip (brownout) shows up too.
struct LogLine { uint32_t t; char ev; int16_t a, b; };
#define LOG_MAGIC 0x4C4F4731
#define LOG_N 60
RTC_NOINIT_ATTR static struct { uint32_t magic, n; LogLine l[LOG_N]; } lg;
static void logEv(char ev, int a = 0, int b = 0) {
  if (lg.magic != LOG_MAGIC) { memset(&lg, 0, sizeof lg); lg.magic = LOG_MAGIC; }
  lg.l[lg.n++ % LOG_N] = {(uint32_t)time(nullptr), ev, (int16_t)a, (int16_t)b};
}
static void logDump() {
  Serial.println("LOG  B=boot(reset reason, wake pin) U=usb(on, mV) S=sleep(motion armed, tries) V=voice start(mV) E=voice end(lowest mV) R=rotated(rotation, g x100)");
  for (uint32_t i = lg.n > LOG_N ? lg.n - LOG_N : 0; i < lg.n; i++) { LogLine& x = lg.l[i % LOG_N]; Serial.printf("%lu %c %d %d\n", (unsigned long)x.t, x.ev, x.a, x.b); delay(2); }
  Serial.println("END");
}
static bool simBattery = false;                                // 'b': behave as if on battery, until the next sleep

// ---------------------------------------------------------------- automatic rotation
static void rotate() {
  static uint32_t t = 0; static int cnt = 0; float g[3];
  if (!imuOk || millis() - t < 120) return;
  t = millis();
  if (!imuRead(g)) return;
  uint8_t want = g[1] > 0.45f ? 1 : (g[1] < -0.45f ? 3 : rot);      // flat on the table: keep what it was
  if (want == rot) { cnt = 0; return; }
  if (++cnt < 3 && millis() > 1500) return;
  cnt = 0; rot = want; M5.Display.setRotation(rot); logEv('R', rot, g[1] * 100);
}

// ---------------------------------------------------------------- power
static void power() {
  static uint32_t t = 0; static int lvl = -1;
  static bool talking = false; static uint32_t tv = 0; static uint16_t low = 0;
  if ((speechState() == SPK_ON) != talking) { talking = !talking; if (talking) low = batteryMv(); logEv(talking ? 'V' : 'E', low); }
  if (talking && millis() - tv > 100) { tv = millis(); uint16_t m = batteryMv(); if (m > 2500 && m < low) low = m; }
  if (!t || millis() - t > 1000) {
    t = millis(); bool u = usbPower() && !simBattery;
    if (u != onUsb) { onUsb = u; lastActive = millis(); pm1Led(u); logEv('U', u, batteryMv()); }
    uint16_t mv = batteryMv(); if (mv > 2500) v.batt = batteryPct(mv);
  }
  struct tm tm; bool night = localNow(tm) && (tm.tm_hour >= 23 || tm.tm_hour < 7);
  int want = night ? 50 : (onUsb ? 200 : (speechState() != SPK_OFF ? 90 : 140));     // on battery the voice gets part of the power
  if (want != lvl) { lvl = want; M5.Display.setBrightness(lvl); }
}
static void sleepNow() {
  Serial.println("Sleep"); Serial.flush();
  M5.Speaker.end(); WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
  M5.Display.setBrightness(0); M5.Display.sleep(); M5.Display.waitDisplay();
  uint32_t t0 = millis(); while ((!digitalRead(PIN_KEY1) || !digitalRead(PIN_KEY2)) && millis() - t0 < 3000) delay(10);
  uint64_t mask = 1ULL << PIN_KEY1 | 1ULL << PIN_KEY2;
  pm1Setup(); pm1BeforeSleep(); pinMode(PIN_IRQ, INPUT_PULLUP); delay(2);
  int tries = 0;
  for (; tries < 20 && !digitalRead(PIN_IRQ); tries++) { pm1Wake(); pm1BeforeSleep(); delay(50); }   // still moving: wait for it to settle
  if (cfg.motionWake && imuOk && digitalRead(PIN_IRQ)) mask |= 1ULL << PIN_IRQ;
  logEv('S', mask >> PIN_IRQ & 1, tries);
  for (int p : {PIN_KEY1, PIN_KEY2, PIN_IRQ}) { rtc_gpio_pullup_en((gpio_num_t)p); rtc_gpio_pulldown_dis((gpio_num_t)p); }
  esp_sleep_enable_ext1_wakeup(mask, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_deep_sleep_start();
}

// ---------------------------------------------------------------- pages
static bool exists(int p) { return p == P_WARN ? wx.wrnN > 0 : (p == P_WEEK2 ? wx.dagN > 7 : true); }
static void go(int dir) { int p = v.page; do p = (p + dir + P_COUNT) % P_COUNT; while (!exists(p)); v.page = p; pageAt = millis(); }

static void serialCmd() {                                      // for testing over USB
  if (!Serial.available()) return;
  switch (Serial.read()) {
    case 'n': go(1); holdAuto = millis() + 30000; break;
    case 's': speechToggle(); break;
    case 'd': logDump(); break;
    case 'b': simBattery = true; Serial.println("Battery mode"); break;
    case 'l': lang = (lang + 1) % L_COUNT; Serial.printf("Language %s\n", LANG_NAME[lang]); break;      // until the next restart
    case 'i': { float g[3] = {0, 0, 0}; imuRead(g); Serial.printf("%s %s board=%d page=%d rot=%d g=%.2f %.2f %.2f imu=%d usb=%d batt=%d%% wifi=%d data=%d age=%ld heap=%u psram=%u\n", FW_NAME, FW_VER, (int)M5.getBoard(), v.page, rot, g[0], g[1], g[2], imuOk, onUsb, v.batt, netUp(), hasData(), hasData() ? (long)(time(nullptr) - wx.okAt) : -1L, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram()); break; }
    case 'x': Serial.print("SCREEN"); Serial.write((uint8_t*)canvas.getBuffer(), SCW * SCH * 2); Serial.flush(); break;
  }
}

static void setupMode(int reason) {                    // ends with a restart
  if (speechState() != SPK_OFF) speechToggle();
  drawSplash(T(T_ST_SETUP), millis()); canvas.pushSprite(0, 0);
  portalBegin(); uint32_t t0 = millis(); bool released = false;
  for (;;) {
    M5.update(); serialCmd(); power(); rotate(); portalLoop();
    drawPortal(AP_NAME, cfg.code.c_str(), T(reason)); canvas.pushSprite(0, 0);
    if (M5.BtnA.isReleased() && M5.BtnB.isReleased()) released = true;
    if (released && cfg.ssid.length() && (M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || millis() - t0 > 300000)) ESP.restart();
    if (!onUsb && millis() - t0 > 300000) sleepNow();
    delay(5);
  }
}

static void buttons() {
  if (swallow) { if (M5.BtnA.isReleased() && M5.BtnB.isReleased() && millis() > 300) { swallow = false; M5.update(); } return; }
  if (M5.BtnA.isPressed() || M5.BtnB.isPressed()) lastActive = millis();
  if (M5.BtnA.wasClicked()) speechToggle();
  if (M5.BtnA.wasHold()) setupMode(T_SU_STOP);
  if (M5.BtnB.wasClicked()) { go(1); holdAuto = millis() + 30000; }
  if (M5.BtnB.wasHold()) { go(-1); holdAuto = millis() + 30000; }
}


void setup() {
  esp_sleep_wakeup_cause_t why = esp_sleep_get_wakeup_cause();
  { uint64_t m = why == ESP_SLEEP_WAKEUP_EXT1 ? esp_sleep_get_ext1_wakeup_status() : 0; logEv('B', esp_reset_reason(), m >> PIN_KEY1 & 1 ? PIN_KEY1 : (m >> PIN_KEY2 & 1 ? PIN_KEY2 : (m >> PIN_IRQ & 1 ? PIN_IRQ : 0))); }
  for (int p : {PIN_KEY1, PIN_KEY2, PIN_IRQ}) { rtc_gpio_deinit((gpio_num_t)p); pinMode(p, INPUT_PULLUP); }
  Serial.begin(115200); Serial.setTxTimeoutMs(50);
  i2cStart(); pm1Wake(); M5.In_I2C.release();                  // wake the power chip first, otherwise the screen is not found
  auto c = M5.config();
  c.fallback_board = m5::board_t::board_M5StickS3; c.internal_imu = false; c.output_power = false; c.clear_display = false; c.led_brightness = 0;
  M5.begin(c);
  M5.Display.setBrightness(0);
  dataMutex = xSemaphoreCreateMutex();
  cfgLoad(); pm1Setup();
  if (why == ESP_SLEEP_WAKEUP_UNDEFINED || !imuOk) imuOk = imuSetup();
  Serial.printf("\n%s %s, board %d, wake %d, motion sensor %s\n", FW_NAME, FW_VER, (int)M5.getBoard(), (int)why, imuOk ? "ok" : "FAILED");
  onUsb = usbPower(); pm1Led(onUsb);
  M5.BtnA.setHoldThresh(3000); M5.BtnB.setHoldThresh(600);
  canvas.setColorDepth(16); canvas.setPsram(false);
  if (!canvas.createSprite(SCW, SCH)) { canvas.setPsram(true); canvas.createSprite(SCW, SCH); }
  drawInit(&canvas);
  rotate(); M5.Display.setRotation(rot);
  v.ms = millis(); if (hasData()) drawPage(v); else drawSplash(T(T_ST_START), v.ms);
  canvas.pushSprite(0, 0); power();
  if (!cfg.ssid.length()) setupMode(T_SU_NEW);
  netStart();
  lastActive = pageAt = millis();
}

void loop() {
  static uint32_t frame = 0;
  M5.update(); buttons(); serialCmd(); rotate(); power(); portalLoop(); speechLoop();
  uint32_t now = millis();
  if (newData) { newData = false; if (!exists(v.page)) go(1); }

  if (const char* e = speechError()) { snprintf(toast, sizeof(toast), "%s", e); toastAt = now; }
  if (toastAt && now - toastAt > 3500) toastAt = 0;

  int sp = speechPage();                                       // the screen follows the voice
  if (speechState() != SPK_OFF) { lastActive = pageAt = now; if (sp >= 0 && exists(sp)) v.page = sp; }
  else if (cfg.autoPage && hasData() && now - pageAt > (onUsb ? DWELL[v.page] : 7000) && (!holdAuto || (int32_t)(now - holdAuto) >= 0)) { holdAuto = 0; go(1); }

  if (!onUsb && now - lastActive > SCREEN_MS && speechQuiet()) sleepNow();

  if (now - frame >= 33) {
    frame = now;
    v.ms = now; v.usb = onUsb; v.wifi = netUp(); v.updateFailed = updateFailed; v.speak = speechState(); v.level = speechLevel(); v.toast = toastAt ? toast : nullptr; v.status = netStatus;
    drawPage(v); canvas.pushSprite(0, 0);
  }
  delay(2);
}
