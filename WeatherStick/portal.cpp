// WeatherStick - settings and the setup page. First start: own Wi-Fi network with a QR code on the screen.
// Afterwards the same page is at http://weatherstick.local (user name admin, password = the access code) while on USB power.
#include "net.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>

static Preferences prefs;
static WebServer server(80);
static DNSServer dns;
static String nets;
static uint32_t restartAt = 0;

void cfgSave() {
  prefs.begin("wstick", false);
  prefs.putString("ssid", cfg.ssid); prefs.putString("pass", cfg.pass); prefs.putString("code", cfg.code); prefs.putString("place", cfg.place);
  prefs.putFloat("lat", cfg.lat); prefs.putFloat("lon", cfg.lon);
  prefs.putBool("motion", cfg.motionWake); prefs.putBool("auto", cfg.autoPage); prefs.putUChar("vol", cfg.volume); prefs.putUChar("lang", lang);
  prefs.end();
}
void cfgLoad() {
  prefs.begin("wstick", false);
  cfg.ssid = prefs.getString("ssid", ""); cfg.pass = prefs.getString("pass", ""); cfg.code = prefs.getString("code", ""); cfg.place = prefs.getString("place", "");
  cfg.lat = prefs.getFloat("lat", 0); cfg.lon = prefs.getFloat("lon", 0);
  cfg.motionWake = prefs.getBool("motion", true); cfg.autoPage = prefs.getBool("auto", true); cfg.volume = prefs.getUChar("vol", 1) % 3; lang = prefs.getUChar("lang", L_EN) % L_COUNT;
  prefs.end();
  if (cfg.code.length() < 8) { char b[12]; snprintf(b, sizeof(b), "%08lu", (unsigned long)(esp_random() % 100000000UL)); cfg.code = b; cfgSave(); }
}

static String esc(const String& s) {
  String o; for (unsigned i = 0; i < s.length(); i++) { char c = s[i]; if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '"') o += "&quot;"; else if (c == '\'') o += "&#39;"; else o += c; }
  return o;
}
static void scan() {
  nets = ""; int n = WiFi.scanNetworks();
  for (int i = 0; i < n && i < 20; i++) if (WiFi.SSID(i).length()) nets += "<option value=\"" + esc(WiFi.SSID(i)) + "\">";
  WiFi.scanDelete();
}
static bool allowed() {                                      // whoever is on the setup network already knows the code
  if (portalActive || server.authenticate("admin", cfg.code.c_str())) return true;
  server.requestAuthentication(); return false;
}
static const char HEAD[] PROGMEM = "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><title>WeatherStick</title>"
  "<style>body{font-family:system-ui,sans-serif;background:#0f1e3c;color:#fff;margin:0;padding:16px}main{max-width:460px;margin:auto}h1{font-size:1.5em}"
  "label{display:block;margin:14px 0 4px;font-size:.9em;color:#aac}input,select{width:100%;box-sizing:border-box;padding:11px;border-radius:8px;border:0;font-size:1em}"
  ".c{display:flex;gap:10px;align-items:center;color:#fff}.c input{width:22px;height:22px}button{margin-top:20px;width:100%;padding:13px;border:0;border-radius:8px;background:#4ea1ff;color:#fff;font-size:1.05em}"
  "button.red{background:#c0392b}small{color:#9ab;display:block;margin-top:4px}a{color:#7bf}summary{margin-top:16px;color:#7bf}</style><main>";
static void message(int code, const char* t) { server.send(code, "text/html; charset=utf-8", String(FPSTR(HEAD)) + "<h1>WeatherStick</h1><p>" + t + "</p><p><a href=/>" + T(T_S_BACK) + "</a></p></main>"); }

static void label(String& h, int id) { h += "<label>"; h += T(id); h += "</label>"; }
static void root() {
  if (!allowed()) return;
  // language: picked at the top of the page, otherwise the saved one, or on first use the language of the phone
  uint8_t saved = lang;
  if (server.hasArg("lang")) lang = constrain(server.arg("lang").toInt(), 0, L_COUNT - 1);
  else if (!cfg.ssid.length()) { String a = server.header("Accept-Language").substring(0, 2); a.toLowerCase(); for (int i = 0; i < L_COUNT; i++) if (a == LANG_CODE[i]) lang = i; }
  bool loc = cfg.lat != 0 || cfg.lon != 0;
  String h; h.reserve(7000); h = FPSTR(HEAD);
  h += "<h1>WeatherStick</h1><form method=post action=/save><label>Language / Taal / Sprache / Langue / 语言</label><select name=lang onchange=\"location='/?lang='+this.value\">";
  for (int i = 0; i < L_COUNT; i++) h += "<option value=" + String(i) + (lang == i ? " selected>" : ">") + LANG_NAME[i] + "</option>";
  h += "</select>"; label(h, T_S_SSID);
  h += "<input name=ssid list=nets required maxlength=32 value=\"" + esc(cfg.ssid) + "\"><datalist id=nets>" + nets + "</datalist>";
  if (portalActive) h += String("<small><a href='/scan?lang=") + lang + "'>" + T(T_S_SCAN) + "</a></small>";
  label(h, T_S_PASS); h += String("<input name=pass type=password maxlength=63 autocomplete=off placeholder=\"") + (cfg.ssid.length() ? T(T_S_KEEP) : "") + "\">";
  label(h, T_S_PLACE); h += "<input name=place required maxlength=40 value=\"" + esc(cfg.place) + "\"><small>" + T(T_S_LOOKUP) + "</small>";
  h += String("<details><summary>") + T(T_S_EXACT) + "</summary>"; label(h, T_S_LAT); h += "<input name=lat placeholder='52.3676' value='" + (loc ? String(cfg.lat, 4) : String()) + "'>";
  label(h, T_S_LON); h += "<input name=lon placeholder='4.9041' value='" + (loc ? String(cfg.lon, 4) : String()) + "'></details>";
  label(h, T_S_VOL); h += "<select name=vol>";
  for (int i = 0; i < 3; i++) h += "<option value=" + String(i) + (cfg.volume == i ? " selected>" : ">") + T(T_S_V0 + i) + "</option>";
  h += String("</select><label class=c><input type=checkbox name=motion ") + (cfg.motionWake ? "checked" : "") + ">" + T(T_S_MOVE) + "</label>";
  h += String("<label class=c><input type=checkbox name=auto ") + (cfg.autoPage ? "checked" : "") + ">" + T(T_S_AUTO) + "</label>";
  label(h, T_S_CODE); h += String("<input name=code minlength=8 maxlength=32 autocomplete=off placeholder=\"") + T(T_S_KEEP) + "\"><small>" + T(T_S_CODEX) + "</small>";
  h += String("<button>") + T(T_S_SAVE) + "</button></form><form method=post action=/reset onsubmit=\"return confirm('" + T(T_S_SURE) + "')\"><button class=red>" + T(T_S_RESET) + "</button></form></main>";
  lang = saved;
  server.sendHeader("Cache-Control", "no-store"); server.send(200, "text/html; charset=utf-8", h);
}
static void save() {
  if (!allowed()) return;
  String ssid = server.arg("ssid"), pass = server.arg("pass"), code = server.arg("code"), place = server.arg("place"), a = server.arg("lat"), o = server.arg("lon");
  code.trim(); place.trim(); a.trim(); o.trim(); a.replace(',', '.'); o.replace(',', '.');
  if (server.hasArg("lang")) lang = constrain(server.arg("lang").toInt(), 0, L_COUNT - 1);
  if (!ssid.length() || ssid.length() > 32) return message(400, T(T_E_SSID));
  if (pass.length() > 63) return message(400, T(T_E_PASS));
  if (code.length() && (code.length() < 8 || code.length() > 32)) return message(400, T(T_E_CODE));
  for (unsigned i = 0; i < code.length(); i++) if (!isalnum((uint8_t)code[i])) return message(400, T(T_E_CODE));
  if (!place.length() || place.length() > 120) return message(400, T(T_E_PLACE));
  float lat = a.toFloat(), lon = o.toFloat();
  if (lat < -90 || lat > 90 || lon < -180 || lon > 180) return message(400, T(T_E_COORD));
  bool had = cfg.lat != 0 || cfg.lon != 0, same = had && a == String(cfg.lat, 4) && o == String(cfg.lon, 4);
  if (same) { if (!place.equalsIgnoreCase(cfg.place)) cfg.lat = cfg.lon = 0; }      // new place, old coordinates: look them up again
  else if (a.length() && o.length()) { cfg.lat = lat; cfg.lon = lon; } else cfg.lat = cfg.lon = 0;
  if (ssid != cfg.ssid || pass.length()) cfg.pass = pass;
  cfg.ssid = ssid; cfg.place = place; if (code.length()) cfg.code = code;
  cfg.volume = server.arg("vol").toInt() % 3; cfg.motionWake = server.hasArg("motion"); cfg.autoPage = server.hasArg("auto");
  cfgSave(); message(200, T(T_S_SAVED)); restartAt = millis() + 900;
}
static void reset() { if (!allowed()) return; prefs.begin("wstick", false); prefs.clear(); prefs.end(); message(200, T(T_S_ERASED)); restartAt = millis() + 900; }
static void routes() {
  static bool done = false; if (done) return; done = true;
  static const char* keep[] = {"Accept-Language"}; server.collectHeaders(keep, 1);
  server.on("/", HTTP_GET, root); server.on("/save", HTTP_POST, save); server.on("/reset", HTTP_POST, reset);
  server.on("/scan", HTTP_GET, [] { if (!allowed()) return; scan(); server.sendHeader("Location", server.hasArg("lang") ? "/?lang=" + server.arg("lang") : String("/"), true); server.send(302, "text/plain", ""); });
  server.onNotFound([] { if (portalActive) { server.sendHeader("Location", "http://192.168.4.1/", true); server.send(302, "text/plain", ""); } else server.send(404, "text/plain", "Not found"); });
}
static bool up = false;
void portalBegin() {
  portalActive = true; delay(150);
  WiFi.setAutoReconnect(false); WiFi.mode(WIFI_STA); WiFi.disconnect(); delay(100); scan();
  WiFi.mode(WIFI_AP_STA); WiFi.softAP(AP_NAME, cfg.code.c_str()); delay(200);
  dns.start(53, "*", WiFi.softAPIP()); routes(); if (up) server.close(); server.begin(); up = true;
}
void portalLoop() {
  if (portalActive) dns.processNextRequest();
  else if (!up) { if (!netUp()) return; routes(); server.begin(); up = true; MDNS.begin(HOST_NAME); MDNS.addService("http", "tcp", 80); }
  server.handleClient();
  if (restartAt && (int32_t)(millis() - restartAt) >= 0) ESP.restart();
}
