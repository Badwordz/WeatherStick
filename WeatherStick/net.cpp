// WeatherStick - Wi-Fi and weather data (Open-Meteo, free, no key). Runs in its own task on core 0, so the animations never stall.
#include "net.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>

volatile bool onUsb = false, updateFailed = false, newData = false, portalActive = false;
const char* volatile netStatus = "";
static const uint32_t EVERY_S = 600, RETRY_MS = 60000;
static uint32_t nextTry = 0;

bool netUp() { return WiFi.status() == WL_CONNECTED; }
bool clockOk() { return time(nullptr) > 1700000000; }
bool localNow(struct tm& t) { if (!clockOk()) return false; time_t x = time(nullptr) + wx.utcOffset; gmtime_r(&x, &t); return true; }
static bool stale() { return !hasData() || !clockOk() || (uint32_t)time(nullptr) - wx.okAt >= EVERY_S; }

// ---------------------------------------------------------------- HTTPS
static bool getJson(const String& url, JsonDocument& doc) {
  WiFiClientSecure client; client.setInsecure(); client.setHandshakeTimeout(8);                 // public weather data only
  HTTPClient http; http.setConnectTimeout(8000); http.setTimeout(10000); http.useHTTP10(true);
  if (!http.begin(client, url)) return false;
  int code = http.GET();
  if (code != HTTP_CODE_OK) { Serial.printf("HTTP %d\n", code); http.end(); return false; }
  DeserializationError e = deserializeJson(doc, http.getStream());
  http.end();
  if (e) Serial.printf("JSON: %s\n", e.c_str());
  return !e;
}
bool httpGet(const String& url, uint8_t* buf, size_t max, size_t& len) {
  WiFiClientSecure client; client.setInsecure(); client.setHandshakeTimeout(8);
  HTTPClient http; http.setConnectTimeout(8000); http.setTimeout(8000); http.useHTTP10(true); http.setUserAgent("Mozilla/5.0");
  len = 0;
  if (!http.begin(client, url)) return false;
  int code = http.GET();
  if (code != HTTP_CODE_OK) { Serial.printf("HTTP %d\n", code); http.end(); return false; }
  int total = http.getSize(); auto* s = http.getStreamPtr(); uint32_t last = millis();
  while (len < max && (total < 0 || (int)len < total) && millis() - last < 5000) {
    int a = s->available();
    if (a > 0) { int r = s->read(buf + len, min((size_t)a, max - len)); if (r > 0) { len += r; last = millis(); } }
    else if (!s->connected()) break;
    else delay(2);
  }
  http.end();
  return len > 0 && (total < 0 || (int)len == total);
}
static String enc(const String& s) { String o; char b[4]; for (unsigned i = 0; i < s.length(); i++) { uint8_t c = s[i]; if (isalnum(c)) o += (char)c; else { snprintf(b, sizeof(b), "%%%02X", c); o += b; } } return o; }

// ---------------------------------------------------------------- place name -> coordinates
static bool findPlace() {
  JsonDocument d;
  if (!getJson(String("https://geocoding-api.open-meteo.com/v1/search?count=1&language=") + LANG_CODE[lang] + "&format=json&name=" + enc(cfg.place), d)) { netStatus = T(T_ST_NONET); return false; }
  JsonObject r = d["results"][0];
  if (r.isNull()) { netStatus = T(T_ST_PLACE); return false; }
  cfg.lat = r["latitude"] | 0.0f; cfg.lon = r["longitude"] | 0.0f; cfgSave();
  Serial.printf("Place: %s, %s (%.3f, %.3f)\n", (const char*)(r["name"] | ""), (const char*)(r["country"] | ""), cfg.lat, cfg.lon);
  return true;
}

// ---------------------------------------------------------------- weather
static void parseDate(const char* s, Dag& d) {
  int y = 2000, m = 1, dd = 1; sscanf(s, "%d-%d-%d", &y, &m, &dd);
  static const int8_t T[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4}; int yy = m < 3 ? y - 1 : y;
  d.wday = (yy + yy / 4 - yy / 100 + yy / 400 + T[constrain(m, 1, 12) - 1] + dd) % 7; d.mday = dd; d.mon = m;
}
static bool fetchWeather() {
  JsonDocument doc;
  if (!getJson("https://api.open-meteo.com/v1/forecast?latitude=" + String(cfg.lat, 4) + "&longitude=" + String(cfg.lon, 4) +
      "&current=temperature_2m,apparent_temperature,relative_humidity_2m,is_day,precipitation,weather_code,pressure_msl,wind_speed_10m,wind_direction_10m,wind_gusts_10m"
      "&hourly=temperature_2m,precipitation_probability,pressure_msl,weather_code,wind_speed_10m,wind_gusts_10m"
      "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,precipitation_sum,uv_index_max,sunrise,sunset"
      "&minutely_15=precipitation&forecast_minutely_15=9&timezone=auto&forecast_days=14&forecast_hours=24&wind_speed_unit=kmh", doc)) return false;
  JsonObject c = doc["current"]; if (c.isNull()) return false;
  static Weather w; memset(&w, 0, sizeof w);
  w.magic = WX_MAGIC; w.utcOffset = doc["utc_offset_seconds"] | 0; w.okAt = time(nullptr); w.aqiNu = w.pm25Nu = -1;
  Nu& n = w.nu;
  n.temp = c["temperature_2m"] | 0.0f; n.feels = c["apparent_temperature"] | n.temp; n.hum = c["relative_humidity_2m"] | 0; n.isDay = (c["is_day"] | 1) == 1;
  n.precip = c["precipitation"] | 0.0f; n.code = c["weather_code"] | 0; n.press = c["pressure_msl"] | 1013.0f;
  n.wind = c["wind_speed_10m"] | 0.0f; n.windDir = c["wind_direction_10m"] | 0; n.gust = c["wind_gusts_10m"] | 0.0f;
  JsonObject d = doc["daily"];
  w.dagN = min((int)d["time"].size(), 14);
  for (int i = 0; i < w.dagN; i++) {
    Dag& q = w.dag[i]; q.code = d["weather_code"][i] | 0; q.tmax = d["temperature_2m_max"][i] | 0.0f; q.tmin = d["temperature_2m_min"][i] | 0.0f;
    q.pop = d["precipitation_probability_max"][i] | 0; q.regen = d["precipitation_sum"][i] | 0.0f; parseDate(d["time"][i] | "2000-01-01", q);
  }
  w.uvMax = d["uv_index_max"][0] | 0.0f; w.regenVandaag = d["precipitation_sum"][0] | 0.0f;
  const char *sr = d["sunrise"][0] | "", *ss = d["sunset"][0] | "";
  snprintf(w.zonop, 6, "%s", strlen(sr) >= 16 ? sr + 11 : "--:--"); snprintf(w.zononder, 6, "%s", strlen(ss) >= 16 ? ss + 11 : "--:--");
  JsonObject h = doc["hourly"];
  w.uurN = min((int)h["time"].size(), 24);
  for (int i = 0; i < w.uurN; i++) {
    const char* ts = h["time"][i] | ""; bool ok = strlen(ts) >= 13; Uur& u = w.uur[i];
    u.h = ok ? atoi(ts + 11) : 0; u.key = ok ? atoi(ts + 8) * 24 + u.h : 0; u.t = h["temperature_2m"][i] | 0.0f; u.pop = h["precipitation_probability"][i] | 0;
    u.code = h["weather_code"][i] | 0; u.wind = h["wind_speed_10m"][i] | 0.0f; u.aqi = -1; w.uurGust[i] = h["wind_gusts_10m"][i] | 0.0f;
  }
  if (h["pressure_msl"].size() > 3) w.drukTrend = (h["pressure_msl"][3] | 0.0f) - (h["pressure_msl"][0] | 0.0f);
  JsonArray mt = doc["minutely_15"]["time"], mp = doc["minutely_15"]["precipitation"];
  for (int i = 0; i < (int)mt.size() && w.rrN < 12; i++) {
    const char* ts = mt[i] | ""; if (strlen(ts) < 16) continue;
    w.rrMin[w.rrN] = atoi(ts + 11) * 60 + atoi(ts + 14); w.rrMmh[w.rrN++] = (mp[i] | 0.0f) * 4.0f;   // mm per quarter -> mm/h
  }
  DataLock lk; wx = w; berekenWaarschuwingen(); berekenStook();
  return true;
}
static bool fetchAir() {                                          // no air data = burn advice based on the wind only
  JsonDocument doc;
  if (!getJson("https://air-quality-api.open-meteo.com/v1/air-quality?latitude=" + String(cfg.lat, 4) + "&longitude=" + String(cfg.lon, 4) +
      "&current=european_aqi,pm2_5&hourly=european_aqi&timezone=auto&forecast_days=2", doc)) return false;
  DataLock lk;
  wx.aqiNu = doc["current"]["european_aqi"] | -1.0f; wx.pm25Nu = doc["current"]["pm2_5"] | -1.0f; wx.heeftAq = wx.aqiNu >= 0;
  JsonArray t = doc["hourly"]["time"], a = doc["hourly"]["european_aqi"];
  for (int j = 0; j < (int)t.size(); j++) {
    const char* ts = t[j] | ""; if (strlen(ts) < 13) continue;
    int key = atoi(ts + 8) * 24 + atoi(ts + 11);
    for (int i = 0; i < wx.uurN; i++) if (wx.uur[i].key == key) { wx.uur[i].aqi = (int)lroundf(a[j] | -1.0f); break; }
  }
  berekenStook();
  return true;
}

// ---------------------------------------------------------------- task
static bool connectWifi() {
  netStatus = T(T_ST_WIFI);
  WiFi.mode(WIFI_STA); WiFi.setHostname(HOST_NAME); WiFi.setAutoReconnect(true); WiFi.setSleep(!onUsb);
  WiFi.begin(cfg.ssid.c_str(), cfg.pass.c_str());
  for (uint32_t t = millis(); !netUp() && millis() - t < 15000 && !portalActive;) delay(50);
  if (!netUp()) { netStatus = T(T_ST_NOWIFI); WiFi.disconnect(true); return false; }
  Serial.printf("Wi-Fi: http://%s.local or http://%s, %d dBm\n", HOST_NAME, WiFi.localIP().toString().c_str(), WiFi.RSSI());
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  for (int i = 0; i < 50 && !clockOk(); i++) delay(100);
  return true;
}
static void task(void*) {
  int airTries = 0; uint32_t airAt = 0;                          // air quality comes second and never keeps the voice waiting
  for (;; delay(50)) {
    if (portalActive || !cfg.ssid.length()) continue;
    bool voice = speechWanted(), due = stale() && (int32_t)(millis() - nextTry) >= 0;
    if (!netUp()) {
      if (!voice && !due && !(onUsb && (int32_t)(millis() - nextTry) >= 0)) continue;       // on battery the radio stays off while the data is fresh
      if (!connectWifi()) { nextTry = millis() + 20000; updateFailed = true; if (voice) speechFetch(); continue; }
    }
    if (voice) { speechFetch(); continue; }
    if (due) {
      netStatus = T(T_ST_GET);
      bool ok = (cfg.lat != 0 || cfg.lon != 0 || findPlace());
      if (ok && !(ok = fetchWeather())) netStatus = T(T_ST_RETRY);
      if (ok) { newData = true; airTries = 3; airAt = millis(); }
      updateFailed = !ok; nextTry = millis() + (ok ? 1000 : hasData() ? RETRY_MS : 10000);
      Serial.printf("Update %s, heap %u, largest %u, stack left %u\n", ok ? "ok" : "FAILED", (unsigned)ESP.getFreeHeap(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)uxTaskGetStackHighWaterMark(nullptr));
      continue;
    }
    if (airTries && (int32_t)(millis() - airAt) >= 0) { airTries = fetchAir() ? 0 : airTries - 1; airAt = millis() + 30000; }
  }
}
void netStart() { xTaskCreatePinnedToCore(task, "net", 30000, nullptr, 1, nullptr, 0); }
