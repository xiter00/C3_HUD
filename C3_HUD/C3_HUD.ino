#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <time.h>
#include <sys/time.h>
#include <math.h>
#include "driver/gpio.h"
#include "esp_sleep.h"

#include "config.h"
#include "web_ui.h"
#include "video_mjpeg.h"

// ===================== GLOBAL STATE (SESUAI EXTERN config.h) =====================
AppConfig                cfg;
RTC_DATA_ATTR RtcState   rtcState;
RuntimeState             rt;

static WebServer         server(80);

// Timer loop & tombol
static uint32_t lastBatReadMs    = 0;
static uint32_t lastHistMs       = 0;
static uint32_t lastRenderMs     = 0;

static bool     btnLastRaw       = HIGH;
static bool     btnState         = HIGH;
static uint32_t btnDebounceMs    = 0;
static uint32_t btnPressMs       = 0;
static uint32_t btnLastRelMs     = 0;
static uint8_t  btnClickCount    = 0;

// Deferred actions (eksekusi setelah HTTP response selesai terkirim)
enum PendingAction : uint8_t {
  ACT_NONE     = 0,
  ACT_SLEEP    = 1,
  ACT_RESTART  = 2,
  ACT_WIFI_OFF = 3,
  ACT_FACTORY  = 4,
  ACT_NTP      = 5
};
static uint8_t  pendingAct   = ACT_NONE;
static uint32_t pendingActMs = 0;

// State upload multipart LittleFS
static File   upFile;
static bool   upOk       = true;
static String upErr      = "";
static char   upPath[40] = { 0 };

// ===================== HELPER UMUM =====================
static void triggerPopup(const char* msg, uint16_t sec) {
  if (!msg || msg[0] == '\0') return;
  safeStrCopy(rt.popupMsg, sizeof(rt.popupMsg), msg);
  rt.popupActive  = true;
  rt.popupUntilMs = millis() + (uint32_t)constrain((int)sec, 1, 20) * 1000UL;
}

static uint32_t parseHexColor(const String& s, uint32_t fallback) {
  String t = s;
  t.trim();
  if (t.startsWith("#")) t.remove(0, 1);
  else if (t.startsWith("0x") || t.startsWith("0X")) t.remove(0, 2);
  if (t.length() != 6) return fallback;
  char* endPtr = nullptr;
  unsigned long val = strtoul(t.c_str(), &endPtr, 16);
  if (endPtr && *endPtr != '\0') return fallback;
  return (uint32_t)(val & 0xFFFFFFUL);
}

static void syncRtcFromCfg() {
  rtcState.magic           = RTC_MAGIC;
  rtcState.activeMode      = cfg.activeMode;
  rtcState.rotation        = cfg.rotation;
  rtcState.brightness      = cfg.brightness;
  rtcState.brightPresetIdx = cfg.brightPresetIdx;
  rtcState.autoCycle       = cfg.autoCycle;
  rtcState.clockValid      = rt.clockValid ? 1 : 0;
  rtcState.savedEpoch      = (int64_t)time(nullptr);
}

static void scheduleAction(uint8_t act, uint32_t delayMs = 220UL) {
  pendingAct   = act;
  pendingActMs = millis() + delayMs;
}

// ===================== GANTI MODE, ROTASI & KECERAHAN =====================
static void switchMode(uint8_t newMode) {
  newMode %= MODE_COUNT;
  if (newMode == cfg.activeMode) return;

  uint8_t oldMode = cfg.activeMode;
  if (oldMode == MODE_VIDEO) {
    videoStop(); // Lepas buffer 16-24 KB segera saat keluar mode video
  }

  rt.prevMode     = oldMode;
  cfg.activeMode  = newMode;
  rt.lastCycleMs  = millis();
  if (cfg.transFx) {
    rt.transActive  = true;
    rt.transStartMs = millis();
  }
  if (newMode == MODE_VIDEO) {
    videoScanFiles();
    videoResetView();
  }
  syncRtcFromCfg();
}

static uint8_t nextEnabledMode(uint8_t current) {
  uint8_t mask = cfg.modeMask ? cfg.modeMask : 0xFF;
  for (uint8_t step = 1; step <= MODE_COUNT; step++) {
    uint8_t cand = (current + step) % MODE_COUNT;
    if ((mask >> cand) & 1) return cand;
  }
  return current;
}

static void applyRotationChange(uint8_t newRot) {
  cfg.rotation = newRot & 0x03;
  displayApplyRotation();
  videoOnRotationChanged();
  syncRtcFromCfg();
}

static void rotateByButton() {
  uint8_t nextRot = cfg.rotation;
  if (cfg.rotMode == 0) {
    // 2 arah: Landscape (1/3) <-> Portrait (0/2)
    nextRot = (cfg.rotation == 1 || cfg.rotation == 3) ? 0 : 1;
  } else {
    // 4 arah: 0 -> 1 -> 2 -> 3
    nextRot = (cfg.rotation + 1) & 0x03;
  }
  applyRotationChange(nextRot);
  triggerPopup((nextRot == 1 || nextRot == 3) ? "LANDSCAPE" : "PORTRAIT", 2);
}

static void cycleBrightnessByButton() {
  cfg.brightPresetIdx = (cfg.brightPresetIdx + 1) % 3;
  cfg.brightness      = BRIGHT_PRESETS[cfg.brightPresetIdx];
  displaySetBrightness(cfg.brightness);
  syncRtcFromCfg();
  char bMsg[20];
  snprintf(bMsg, sizeof(bMsg), "BRIGHT %u%%", cfg.brightness);
  triggerPopup(bMsg, 2);
}

// ===================== BATERAI (2x 300k OHM + SUHU CHIP) =====================
static int voltToPercent(float v) {
  float span = cfg.vMax - cfg.vMin;
  if (span < 0.20f) span = 0.90f;
  // Normalisasi batas vMin..vMax ke kurva discharge Li-ion 3.30..4.20V
  float vNorm = 3.30f + ((v - cfg.vMin) / span) * (4.20f - 3.30f);

  static const float vTbl[10] = { 3.30f, 3.40f, 3.50f, 3.60f, 3.70f, 3.80f, 3.90f, 4.00f, 4.10f, 4.20f };
  static const int   pTbl[10] = {     0,     5,    12,    22,    40,    55,    70,    82,    92,   100 };

  if (vNorm <= vTbl[0]) return 0;
  if (vNorm >= vTbl[9]) return 100;
  for (int i = 0; i < 9; i++) {
    if (vNorm >= vTbl[i] && vNorm <= vTbl[i + 1]) {
      float t = (vNorm - vTbl[i]) / (vTbl[i + 1] - vTbl[i]);
      return pTbl[i] + (int)(t * (pTbl[i + 1] - pTbl[i]) + 0.5f);
    }
  }
  return 0;
}

static void pushVoltHist(float v) {
  rt.voltHist[rt.voltHistIdx] = v;
  rt.voltHistIdx = (uint8_t)((rt.voltHistIdx + 1) % VOLT_HIST_LEN);
  if (rt.voltHistCount < VOLT_HIST_LEN) rt.voltHistCount++;
}

static void readBattery() {
  // 6x dummy read agar kapasitor S/H internal ADC stabil pada impedansi 300k/300k
  for (int i = 0; i < 6; i++) {
    analogReadMilliVolts(BAT_PIN);
    delayMicroseconds(250);
  }
  uint32_t sum = 0;
  const int SAMPLES = 32;
  for (int i = 0; i < SAMPLES; i++) {
    sum += analogReadMilliVolts(BAT_PIN);
    delayMicroseconds(200);
  }
  float mv       = (float)sum / (float)SAMPLES;
  float divRatio = (cfg.r1Ohm + cfg.r2Ohm) / max(1.0f, cfg.r2Ohm);
  float vRaw     = (mv / 1000.0f) * divRatio * cfg.calFactor;

  if (!rt.batInit) {
    rt.batAdcMv   = mv;
    rt.batVolt    = vRaw;
    rt.batVoltRef = vRaw;
    rt.batInit    = true;
    pushVoltHist(vRaw);
  } else {
    rt.batAdcMv = rt.batAdcMv * 0.72f + mv * 0.28f;
    rt.batVolt  = rt.batVolt  * 0.72f + vRaw * 0.28f;

    // Deteksi tren charging/discharging dengan histeresis anti kedip palsu
    float delta = rt.batVolt - rt.batVoltRef;
    if (delta >= 0.018f) {
      if (rt.chargeTrendCnt < 6) rt.chargeTrendCnt++;
    } else if (delta <= -0.015f) {
      if (rt.chargeTrendCnt > -6) rt.chargeTrendCnt--;
    } else {
      if (rt.chargeTrendCnt > 0) rt.chargeTrendCnt--;
      else if (rt.chargeTrendCnt < 0) rt.chargeTrendCnt++;
    }
    if (rt.chargeTrendCnt >= 4)      rt.isCharging = true;
    else if (rt.chargeTrendCnt <= -3) rt.isCharging = false;

    rt.batVoltRef = rt.batVoltRef * 0.96f + rt.batVolt * 0.04f;
  }

  rt.batPct = voltToPercent(rt.batVolt);

  float tChip = temperatureRead();
  if (!isnan(tChip) && tChip > -40.0f && tChip < 130.0f) {
    rt.chipTempC = tChip;
  }
}

// ===================== DEEP SLEEP & WAKE GUARD =====================
static void setWifiState(bool enable, bool showNotice = false);

static void enterDeepSleep(bool playFX) {
  syncRtcFromCfg();

  if (cfg.activeMode == MODE_VIDEO) {
    videoStop();
  }
  if (rt.wifiOn) {
    setWifiState(false, false);
  }
  if (playFX) {
    displaySleepFX();
  }

  displaySetBrightness(0);
  tft.sleep();

  // Pastikan tombol benar-benar dilepas sebelum masuk sleep
  uint32_t tWait = millis();
  while (digitalRead(BTN_PIN) == LOW && (millis() - tWait < 3000UL)) {
    delay(10);
  }
  delay(60);

  // Kunci pin backlight LOW selama deep sleep
  pinMode(BLK_PIN, OUTPUT);
  digitalWrite(BLK_PIN, LOW);
  gpio_hold_en((gpio_num_t)BLK_PIN);
  gpio_deep_sleep_hold_en();

  // Aktifkan wake-up active-LOW pada GPIO 5
  gpio_pullup_en((gpio_num_t)BTN_PIN);
  gpio_pulldown_dis((gpio_num_t)BTN_PIN);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << BTN_PIN, ESP_GPIO_WAKEUP_GPIO_LOW);

  esp_deep_sleep_start();
}

static void checkWakeHold() {
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO) {
    uint32_t t0 = millis();
    while (millis() - t0 < BTN_HOLD_WAKE_MS) {
      if (digitalRead(BTN_PIN) == HIGH) {
        // Kepencet singkat -> balik tidur tanpa menyalakan layar
        enterDeepSleep(false);
      }
      delay(10);
    }
    // Tunggu dilepas agar tidak terhitung sebagai klik saat UI mulai
    uint32_t tWait = millis();
    while (digitalRead(BTN_PIN) == LOW && (millis() - tWait < 3000UL)) {
      delay(10);
    }
    delay(40);
  }
}

// ===================== NTP VIA HOTSPOT HP (OPSIONAL) =====================
static bool syncNtpFromHotspot() {
  if (strlen(cfg.staSsid) == 0) return false;
  bool wasWifiOn = rt.wifiOn;
  WiFi.mode(wasWifiOn ? WIFI_AP_STA : WIFI_STA);
  if (wasWifiOn) {
    WiFi.softAP(cfg.apSsid, (strlen(cfg.apPass) >= 8) ? cfg.apPass : nullptr);
  }
  WiFi.begin(cfg.staSsid, cfg.staPass);

  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - t0 < 8000UL)) {
    delay(100);
  }
  bool ok = false;
  if (WiFi.status() == WL_CONNECTED) {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    uint32_t ts = millis();
    while (time(nullptr) < 1700000000L && (millis() - ts < 5000UL)) {
      delay(100);
    }
    if (time(nullptr) >= 1700000000L) {
      ok = true;
      rt.clockValid = true;
      rt.ntpSynced  = true;
      syncRtcFromCfg();
    }
  }
  WiFi.disconnect(true, false);
  if (wasWifiOn) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(cfg.apSsid, (strlen(cfg.apPass) >= 8) ? cfg.apPass : nullptr);
  } else {
    WiFi.mode(WIFI_OFF);
  }
  triggerPopup(ok ? "NTP SYNC OK" : "NTP GAGAL", 2);
  return ok;
}

// ===================== WI-FI AP LOKAL =====================
static void setWifiState(bool enable, bool showNotice) {
  if (enable == rt.wifiOn) return;
  rt.wifiOn = enable;

  if (enable) {
    WiFi.mode(WIFI_AP);
    delay(80);
    const char* pass = (strlen(cfg.apPass) >= 8) ? cfg.apPass : nullptr;
    WiFi.softAP(cfg.apSsid, pass);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    delay(80);
    server.begin();
    rt.lastWifiActivityMs = millis();
    rt.lastUserActivityMs = millis();
    if (showNotice) {
      char msg[44];
      snprintf(msg, sizeof(msg), "AP: %s", cfg.apSsid);
      triggerPopup(msg, 3);
    }
    if (cfg.ntpEnabled && strlen(cfg.staSsid) > 0) {
      scheduleAction(ACT_NTP, 900UL);
    }
  } else {
    server.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    if (showNotice) {
      triggerPopup("WIFI AP OFF", 2);
    }
  }
  if (cfg.activeMode == MODE_VIDEO) {
    videoResetView();
  }
}

// ===================== SANITASI NAMA FILE UPLOAD =====================
static void sanitizeUploadName(const char* raw, char* out, size_t outSz) {
  if (!out || outSz < 8) return;
  const char* base = raw ? raw : "video.mjpeg";
  const char* s1 = strrchr(base, '/');
  const char* s2 = strrchr(base, '\\');
  if (s1 && s1 + 1 > base) base = s1 + 1;
  if (s2 && s2 + 1 > base) base = s2 + 1;

  char clean[38];
  size_t pos = 0;
  for (size_t i = 0; base[i] != '\0' && pos < sizeof(clean) - 1; i++) {
    char c = base[i];
    if (isalnum((unsigned char)c) || c == '.' || c == '_' || c == '-') {
      clean[pos++] = c;
    } else {
      clean[pos++] = '_';
    }
  }
  clean[pos] = '\0';
  if (pos == 0) safeStrCopy(clean, sizeof(clean), "video.mjpeg");

  // Jaga ekstensi bila nama terlalu panjang
  if (pos > 36) {
    safeStrCopy(clean + 30, sizeof(clean) - 30, ".mjpeg");
  }
  snprintf(out, outSz, "/%s", clean);
}

// ===================== WEB SERVER HANDLERS (6 TAB) =====================
static void handleRoot() {
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();
  server.send_P(200, "text/html", WEB_INDEX_HTML);
}

static void handleGetStatus() {
  rt.lastWifiActivityMs = millis();
  size_t fsTotal = LittleFS.totalBytes();
  size_t fsUsed  = LittleFS.usedBytes();
  uint32_t nowMs = millis();

  String out;
  out.reserve(512);
  out += "{";
  out += "\"pct\":" + String(rt.batPct);
  out += ",\"v\":" + String(rt.batVolt, 3);
  out += ",\"mv\":" + String(rt.batAdcMv, 1);
  out += ",\"chg\":" + String(rt.isCharging ? 1 : 0);
  out += ",\"temp\":" + String(rt.chipTempC, 1);
  out += ",\"fsUsed\":" + String((unsigned long)fsUsed);
  out += ",\"fsTotal\":" + String((unsigned long)fsTotal);
  out += ",\"heap\":" + String((unsigned long)ESP.getFreeHeap());
  out += ",\"uptime\":" + String((unsigned long)(nowMs / 1000UL));
  out += ",\"mode\":" + String(cfg.activeMode);
  out += ",\"rot\":" + String(cfg.rotation);
  out += ",\"fps\":" + String(rt.videoFpsActual);
  out += ",\"clkValid\":" + String(rt.clockValid ? 1 : 0);
  out += ",\"epoch\":" + String((long)time(nullptr));
  out += ",\"tmrMs\":" + String((unsigned long)getTimerDisplayMs(nowMs));
  out += ",\"hist\":[";
  for (uint8_t i = 0; i < rt.voltHistCount; i++) {
    int idx = (rt.voltHistIdx + VOLT_HIST_LEN - rt.voltHistCount + i) % VOLT_HIST_LEN;
    if (i > 0) out += ",";
    out += String(rt.voltHist[idx], 3);
  }
  out += "]}";
  server.send(200, "application/json", out);
}

static void handleGetCfg() {
  rt.lastWifiActivityMs = millis();
  server.send(200, "application/json", configToJson(cfg));
}

static void handlePostCfg() {
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();

  uint8_t prevMode = cfg.activeMode;
  uint8_t prevRot  = cfg.rotation;
  uint8_t prevInv  = cfg.invertDisplay;
  uint8_t prevBr   = cfg.brightness;

  // Terapkan preset tema terlebih dahulu (agar warna kustom tetap bisa menimpa saat restore JSON)
  if (server.hasArg("themePreset")) {
    applyThemePreset(cfg, (uint8_t)server.arg("themePreset").toInt());
  }

  if (server.hasArg("rotation"))        cfg.rotation        = (uint8_t)server.arg("rotation").toInt();
  if (server.hasArg("rotMode"))         cfg.rotMode         = (uint8_t)server.arg("rotMode").toInt();
  if (server.hasArg("invertDisplay"))   cfg.invertDisplay   = (uint8_t)server.arg("invertDisplay").toInt();
  if (server.hasArg("brightness"))      cfg.brightness      = (uint8_t)server.arg("brightness").toInt();
  if (server.hasArg("activeMode"))      cfg.activeMode      = (uint8_t)server.arg("activeMode").toInt();
  if (server.hasArg("modeMask"))        cfg.modeMask        = (uint8_t)server.arg("modeMask").toInt();
  if (server.hasArg("autoCycle"))       cfg.autoCycle       = (uint8_t)server.arg("autoCycle").toInt();
  if (server.hasArg("autoCycleSec"))    cfg.autoCycleSec    = (uint16_t)server.arg("autoCycleSec").toInt();
  if (server.hasArg("bgStyle"))         cfg.bgStyle         = (uint8_t)server.arg("bgStyle").toInt();
  if (server.hasArg("btn5Action"))      cfg.btn5Action      = (uint8_t)server.arg("btn5Action").toInt();
  if (server.hasArg("transFx"))         cfg.transFx         = (uint8_t)server.arg("transFx").toInt();
  if (server.hasArg("uiDarkMode"))      cfg.uiDarkMode      = (uint8_t)server.arg("uiDarkMode").toInt();

  if (server.hasArg("rainbowMode"))     cfg.rainbowMode     = (uint8_t)server.arg("rainbowMode").toInt();
  if (server.hasArg("colPrimary"))      cfg.colPrimary      = parseHexColor(server.arg("colPrimary"),   cfg.colPrimary);
  if (server.hasArg("colSecondary"))    cfg.colSecondary    = parseHexColor(server.arg("colSecondary"), cfg.colSecondary);
  if (server.hasArg("colClock"))        cfg.colClock        = parseHexColor(server.arg("colClock"),     cfg.colClock);
  if (server.hasArg("colText"))         cfg.colText         = parseHexColor(server.arg("colText"),      cfg.colText);
  if (server.hasArg("colBg"))           cfg.colBg           = parseHexColor(server.arg("colBg"),        cfg.colBg);

  if (server.hasArg("clockStyle"))      cfg.clockStyle      = (uint8_t)server.arg("clockStyle").toInt();
  if (server.hasArg("clock24h"))        cfg.clock24h        = (uint8_t)server.arg("clock24h").toInt();
  if (server.hasArg("showSeconds"))     cfg.showSeconds     = (uint8_t)server.arg("showSeconds").toInt();
  if (server.hasArg("showDate"))        cfg.showDate        = (uint8_t)server.arg("showDate").toInt();
  if (server.hasArg("showDay"))         cfg.showDay         = (uint8_t)server.arg("showDay").toInt();
  if (server.hasArg("tzOffsetHours"))   cfg.tzOffsetHours   = (int8_t)server.arg("tzOffsetHours").toInt();
  if (server.hasArg("ntpEnabled"))      cfg.ntpEnabled      = (uint8_t)server.arg("ntpEnabled").toInt();
  if (server.hasArg("staSsid"))         safeStrCopy(cfg.staSsid, sizeof(cfg.staSsid), server.arg("staSsid").c_str());
  if (server.hasArg("staPass") && server.arg("staPass").length() > 0) {
    safeStrCopy(cfg.staPass, sizeof(cfg.staPass), server.arg("staPass").c_str());
  }

  if (server.hasArg("textMain"))        safeStrCopy(cfg.textMain,   sizeof(cfg.textMain),   server.arg("textMain").c_str());
  if (server.hasArg("textSub"))         safeStrCopy(cfg.textSub,    sizeof(cfg.textSub),    server.arg("textSub").c_str());
  if (server.hasArg("textStyle"))       cfg.textStyle       = (uint8_t)server.arg("textStyle").toInt();
  if (server.hasArg("textSize"))        cfg.textSize        = (uint8_t)server.arg("textSize").toInt();
  if (server.hasArg("scrollSpeed"))     cfg.scrollSpeed     = (uint8_t)server.arg("scrollSpeed").toInt();
  if (server.hasArg("popupSec"))        cfg.popupSec        = (uint8_t)server.arg("popupSec").toInt();
  if (server.hasArg("badgeNick"))       safeStrCopy(cfg.badgeNick,  sizeof(cfg.badgeNick),  server.arg("badgeNick").c_str());
  if (server.hasArg("badgeMotto"))      safeStrCopy(cfg.badgeMotto, sizeof(cfg.badgeMotto), server.arg("badgeMotto").c_str());
  if (server.hasArg("badgeTag"))        safeStrCopy(cfg.badgeTag,   sizeof(cfg.badgeTag),   server.arg("badgeTag").c_str());

  if (server.hasArg("videoFile")) {
    String vf = server.arg("videoFile");
    if (vf.length() > 0) videoSelectFile(vf.c_str());
    else cfg.videoFile[0] = '\0';
  }
  if (server.hasArg("videoMode"))       cfg.videoMode       = (uint8_t)server.arg("videoMode").toInt();
  if (server.hasArg("videoFps"))        cfg.videoFps        = (uint8_t)server.arg("videoFps").toInt();
  if (server.hasArg("videoOverlay"))    cfg.videoOverlay    = (uint8_t)server.arg("videoOverlay").toInt();
  if (server.hasArg("autoPauseUpload")) cfg.autoPauseUpload = (uint8_t)server.arg("autoPauseUpload").toInt();

  if (server.hasArg("r1Ohm"))           cfg.r1Ohm           = server.arg("r1Ohm").toFloat();
  if (server.hasArg("r2Ohm"))           cfg.r2Ohm           = server.arg("r2Ohm").toFloat();
  if (server.hasArg("calFactor"))       cfg.calFactor       = server.arg("calFactor").toFloat();
  if (server.hasArg("vMin"))            cfg.vMin            = server.arg("vMin").toFloat();
  if (server.hasArg("vMax"))            cfg.vMax            = server.arg("vMax").toFloat();
  if (server.hasArg("lowBatPct"))       cfg.lowBatPct       = (uint8_t)server.arg("lowBatPct").toInt();
  if (server.hasArg("lowBatBlink"))     cfg.lowBatBlink     = (uint8_t)server.arg("lowBatBlink").toInt();
  if (server.hasArg("showAdcMv"))       cfg.showAdcMv       = (uint8_t)server.arg("showAdcMv").toInt();

  if (server.hasArg("apSsid")) {
    String ss = server.arg("apSsid");
    ss.trim();
    if (ss.length() > 0) safeStrCopy(cfg.apSsid, sizeof(cfg.apSsid), ss.c_str());
  }
  if (server.hasArg("apPass")) {
    String pw = server.arg("apPass");
    if (pw.length() >= 8) safeStrCopy(cfg.apPass, sizeof(cfg.apPass), pw.c_str());
  }
  if (server.hasArg("wifiAutoOffMin"))  cfg.wifiAutoOffMin  = (uint8_t)server.arg("wifiAutoOffMin").toInt();
  if (server.hasArg("autoSleepMin"))    cfg.autoSleepMin    = (uint16_t)server.arg("autoSleepMin").toInt();

  sanitizeConfig(cfg);

  if (cfg.rotation != prevRot) {
    displayApplyRotation();
    videoOnRotationChanged();
  }
  if (cfg.invertDisplay != prevInv) {
    displaySetInvert();
  }
  if (cfg.brightness != prevBr) {
    displaySetBrightness(cfg.brightness);
  }
  if (cfg.activeMode != prevMode) {
    uint8_t targetMode = cfg.activeMode;
    cfg.activeMode = prevMode;
    switchMode(targetMode);
  }

  saveConfig(cfg);
  syncRtcFromCfg();
  server.send(200, "application/json", configToJson(cfg));
}

static void handlePostAction() {
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();
  String act = server.arg("do");

  if (act == "next") {
    switchMode(nextEnabledMode(cfg.activeMode));
    server.send(200, "text/plain", "OK");
  } else if (act == "sleep") {
    server.send(200, "text/plain", "OK");
    scheduleAction(ACT_SLEEP);
  } else if (act == "restart") {
    server.send(200, "text/plain", "OK");
    scheduleAction(ACT_RESTART);
  } else if (act == "wifi_off") {
    server.send(200, "text/plain", "OK");
    scheduleAction(ACT_WIFI_OFF);
  } else if (act == "factory") {
    server.send(200, "text/plain", "OK");
    scheduleAction(ACT_FACTORY);
  } else if (act == "sync_ntp") {
    server.send(200, "text/plain", "OK");
    scheduleAction(ACT_NTP, 300UL);
  } else {
    server.send(400, "text/plain", "Unknown action");
  }
}

static void handlePostTime() {
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();
  if (!server.hasArg("epoch")) {
    server.send(400, "text/plain", "Missing epoch");
    return;
  }
  long long ep = atoll(server.arg("epoch").c_str());
  if (ep < 100000LL) {
    server.send(400, "text/plain", "Invalid epoch");
    return;
  }
  if (server.hasArg("tz")) {
    cfg.tzOffsetHours = (int8_t)server.arg("tz").toInt();
    sanitizeConfig(cfg);
    saveConfig(cfg);
  }
  struct timeval tv;
  tv.tv_sec  = (time_t)ep;
  tv.tv_usec = 0;
  settimeofday(&tv, nullptr);
  rt.clockValid = true;
  syncRtcFromCfg();
  server.send(200, "text/plain", "OK");
}

static void handlePostTimer() {
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();
  uint32_t nowMs = millis();

  String cmd = server.arg("cmd");
  bool newCd = server.hasArg("cd") ? (server.arg("cd").toInt() != 0) : rt.timerIsCountdown;
  uint32_t minV = server.hasArg("min") ? (uint32_t)constrain(server.arg("min").toInt(), 0, 180) : 5UL;
  uint32_t secV = server.hasArg("sec") ? (uint32_t)constrain(server.arg("sec").toInt(), 0, 59)  : 0UL;
  uint32_t targetMs = (minV * 60UL + secV) * 1000UL;
  if (newCd && targetMs == 0) targetMs = 60000UL;

  if (cmd == "start") {
    if (newCd != rt.timerIsCountdown) {
      rt.timerIsCountdown = newCd;
      rt.timerElapsedMs   = 0;
      rt.timerTargetMs    = targetMs;
      rt.timerRunning     = false;
    }
    if (!rt.timerRunning) {
      if (rt.timerIsCountdown && (rt.timerElapsedMs == 0 || rt.timerElapsedMs >= rt.timerTargetMs)) {
        rt.timerTargetMs  = targetMs;
        rt.timerElapsedMs = 0;
      }
      rt.timerStartMs = nowMs;
      rt.timerRunning = true;
    }
  } else if (cmd == "pause") {
    if (rt.timerRunning) {
      rt.timerElapsedMs += (nowMs - rt.timerStartMs);
      rt.timerRunning    = false;
    }
  } else if (cmd == "reset") {
    rt.timerIsCountdown = newCd;
    rt.timerRunning     = false;
    rt.timerElapsedMs   = 0;
    rt.timerTargetMs    = targetMs;
  }
  server.send(200, "text/plain", "OK");
}

static void handlePostPopup() {
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();
  String msg = server.arg("msg");
  msg.trim();
  if (msg.length() == 0) {
    server.send(400, "text/plain", "Empty message");
    return;
  }
  uint16_t sec = server.hasArg("sec") ? (uint16_t)server.arg("sec").toInt() : cfg.popupSec;
  triggerPopup(msg.c_str(), sec);
  server.send(200, "text/plain", "OK");
}

static void handlePostCalibrate() {
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();
  float realV = server.arg("realV").toFloat();
  if (realV < 2.50f || realV > 4.50f) {
    server.send(400, "text/plain", "Invalid realV");
    return;
  }
  float divRatio = (cfg.r1Ohm + cfg.r2Ohm) / max(1.0f, cfg.r2Ohm);
  float rawUnscaled = (rt.batAdcMv / 1000.0f) * divRatio;
  if (rawUnscaled < 0.50f) {
    server.send(400, "text/plain", "ADC terlalu rendah");
    return;
  }
  cfg.calFactor = constrain(realV / rawUnscaled, 0.50f, 1.50f);
  saveConfig(cfg);
  rt.batInit = false; // Paksa hitung ulang langsung
  readBattery();
  char buf[48];
  snprintf(buf, sizeof(buf), "{\"calFactor\":%.4f}", cfg.calFactor);
  server.send(200, "application/json", buf);
}

static void handleGetFiles() {
  rt.lastWifiActivityMs = millis();
  videoScanFiles();
  size_t total = LittleFS.totalBytes();
  size_t used  = LittleFS.usedBytes();

  String out;
  out.reserve(512);
  out += "{\"total\":" + String((unsigned long)total);
  out += ",\"used\":" + String((unsigned long)used);
  out += ",\"files\":[";
  uint8_t n = videoGetFileCount();
  for (uint8_t i = 0; i < n; i++) {
    if (i > 0) out += ",";
    out += "{\"name\":\"" + jsonEscape(videoGetFileName(i)) + "\"";
    out += ",\"size\":" + String((unsigned long)videoGetFileSize(i)) + "}";
  }
  out += "]}";
  server.send(200, "application/json", out);
}

static void handleUploadDone() {
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();
  if (upOk) server.send(200, "text/plain", "OK");
  else      server.send(500, "text/plain", upErr.length() ? upErr : "Upload gagal");
}

static void handleUploadData() {
  HTTPUpload& up = server.upload();
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();

  if (up.status == UPLOAD_FILE_START) {
    upOk  = true;
    upErr = "";
    videoPauseForUpload();

    if (!videoMountFS()) {
      upOk  = false;
      upErr = "LittleFS gagal mount";
      return;
    }
    sanitizeUploadName(up.filename.c_str(), upPath, sizeof(upPath));
    if (!vidIsMjpegExt(upPath)) {
      upOk  = false;
      upErr = "Ekstensi wajib .mjpeg / .mjpg";
      return;
    }
    if (LittleFS.exists(upPath)) {
      LittleFS.remove(upPath);
    }
    upFile = LittleFS.open(upPath, "w");
    if (!upFile) {
      upOk  = false;
      upErr = "Gagal buat file di Flash";
    }
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (upOk && upFile && up.currentSize > 0) {
      size_t wr = upFile.write(up.buf, up.currentSize);
      if (wr != up.currentSize) {
        upOk  = false;
        upErr = "Ruang LittleFS penuh";
      }
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (upFile) upFile.close();
    if (!upOk) {
      if (upPath[0] != '\0' && LittleFS.exists(upPath)) LittleFS.remove(upPath);
    } else if (strlen(cfg.videoFile) == 0) {
      safeStrCopy(cfg.videoFile, sizeof(cfg.videoFile), upPath);
      saveConfig(cfg);
    }
    videoResumeAfterUpload();
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (upFile) upFile.close();
    if (upPath[0] != '\0' && LittleFS.exists(upPath)) LittleFS.remove(upPath);
    upOk  = false;
    upErr = "Upload dibatalkan";
    videoResumeAfterUpload();
  }
}

static void handleFileSelect() {
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();
  String nm = server.arg("name");
  if (nm.length() == 0) {
    server.send(400, "text/plain", "Missing name");
    return;
  }
  videoSelectFile(nm.c_str());
  saveConfig(cfg);
  server.send(200, "text/plain", "OK");
}

static void handleFileDelete() {
  rt.lastWifiActivityMs = millis();
  rt.lastUserActivityMs = millis();
  String nm = server.arg("name");
  if (nm.length() == 0) {
    server.send(400, "text/plain", "Missing name");
    return;
  }
  char norm[40];
  vidNormalizePath(nm.c_str(), norm, sizeof(norm));
  if (strcmp(rt.currentPlaying, norm) == 0 || strcmp(cfg.videoFile, norm) == 0) {
    videoCloseFile();
    if (cfg.activeMode == MODE_VIDEO) videoResetView();
  }
  bool removed = LittleFS.remove(norm);
  videoScanFiles();
  saveConfig(cfg);
  if (removed) server.send(200, "text/plain", "OK");
  else         server.send(404, "text/plain", "File not found");
}

static void setupWebRoutes() {
  server.on("/",                HTTP_GET,  handleRoot);
  server.on("/api/status",      HTTP_GET,  handleGetStatus);
  server.on("/api/cfg",         HTTP_GET,  handleGetCfg);
  server.on("/api/cfg",         HTTP_POST, handlePostCfg);
  server.on("/api/action",      HTTP_POST, handlePostAction);
  server.on("/api/time",        HTTP_POST, handlePostTime);
  server.on("/api/timer",       HTTP_POST, handlePostTimer);
  server.on("/api/popup",       HTTP_POST, handlePostPopup);
  server.on("/api/calibrate",   HTTP_POST, handlePostCalibrate);
  server.on("/api/files",       HTTP_GET,  handleGetFiles);
  server.on("/api/upload",      HTTP_POST, handleUploadDone, handleUploadData);
  server.on("/api/file/select", HTTP_POST, handleFileSelect);
  server.on("/api/file/delete", HTTP_POST, handleFileDelete);
  server.onNotFound([]() {
    if (server.uri().startsWith("/api/")) {
      server.send(404, "text/plain", "Not found");
    } else {
      server.sendHeader("Location", "/", true);
      server.send(302, "text/plain", "");
    }
  });
}

// ===================== TOMBOL MULTI-FUNGSI (1x-5x KLIK + HOLD SAAT LEPAS) =====================
static void executeClicks(uint8_t count) {
  rt.lastUserActivityMs = millis();
  if (count == 1) {
    switchMode(nextEnabledMode(cfg.activeMode));
  } else if (count == 2) {
    setWifiState(!rt.wifiOn, true);
  } else if (count == 3) {
    cycleBrightnessByButton();
  } else if (count == 4) {
    rotateByButton();
  } else if (count >= 5) {
    if (cfg.btn5Action == 0) {
      switchMode(MODE_BATT);
    } else {
      cfg.autoCycle  = cfg.autoCycle ? 0 : 1;
      rt.lastCycleMs = millis();
      syncRtcFromCfg();
      triggerPopup(cfg.autoCycle ? "AUTO CYCLE ON" : "AUTO CYCLE OFF", 2);
    }
  }
}

static void handleButton(uint32_t nowMs) {
  bool raw = digitalRead(BTN_PIN);
  if (raw != btnLastRaw) {
    btnDebounceMs = nowMs;
    btnLastRaw    = raw;
  }

  if ((nowMs - btnDebounceMs) >= BTN_DEBOUNCE_MS) {
    if (raw != btnState) {
      btnState = raw;
      rt.lastUserActivityMs = nowMs;

      if (btnState == LOW) {
        btnPressMs      = nowMs;
        rt.holdFeedback = 0;
      } else {
        // Tombol dilepas -> evaluasi tahan vs klik singkat
        uint32_t held   = nowMs - btnPressMs;
        rt.holdFeedback = 0;

        if (held >= BTN_HOLD_RESET_MS) {
          btnClickCount = 0;
          resetWifiCredentials(cfg);
          if (rt.wifiOn) {
            setWifiState(false, false);
            delay(80);
            setWifiState(true, false);
          }
          triggerPopup("WIFI RESET DEFAULT", 3);
        } else if (held >= BTN_HOLD_SLEEP_MS) {
          btnClickCount = 0;
          enterDeepSleep(true);
        } else {
          btnClickCount++;
          btnLastRelMs = nowMs;
        }
      }
    }
  }

  // Indikator live selama tombol sedang ditahan
  if (btnState == LOW) {
    uint32_t held = nowMs - btnPressMs;
    if (held >= BTN_HOLD_RESET_MS)      rt.holdFeedback = 2;
    else if (held >= BTN_HOLD_SLEEP_MS) rt.holdFeedback = 1;
    else                                rt.holdFeedback = 0;
  }

  // Eksekusi jumlah klik setelah jeda atau saat mencapai 5x
  if (btnState == HIGH && btnClickCount > 0) {
    if (btnClickCount >= 5 || (nowMs - btnLastRelMs >= BTN_CLICK_GAP_MS)) {
      uint8_t c = btnClickCount;
      btnClickCount = 0;
      executeClicks(c);
    }
  }
}

// ===================== DEFERRED ACTIONS =====================
static void processPendingAction(uint32_t nowMs) {
  if (pendingAct == ACT_NONE || (int32_t)(nowMs - pendingActMs) < 0) return;
  uint8_t act = pendingAct;
  pendingAct  = ACT_NONE;

  switch (act) {
    case ACT_SLEEP:    enterDeepSleep(true); break;
    case ACT_RESTART:  syncRtcFromCfg(); ESP.restart(); break;
    case ACT_WIFI_OFF: setWifiState(false, true); break;
    case ACT_FACTORY:
      setDefaultConfig(cfg);
      saveConfig(cfg);
      rtcState.magic = 0;
      delay(100);
      ESP.restart();
      break;
    case ACT_NTP:      syncNtpFromHotspot(); break;
    default: break;
  }
}

// ===================== SETUP & LOOP =====================
void setup() {
  // Lepas hold pin backlight setelah deep sleep
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)BLK_PIN);

  pinMode(BLK_PIN, OUTPUT);
  digitalWrite(BLK_PIN, LOW);
  pinMode(BTN_PIN, INPUT_PULLUP);

  // Pastikan wake-up dari deep sleep benar-benar karena tombol ditahan
  checkWakeHold();

  Serial.begin(115200);
  memset(&rt, 0, sizeof(rt));
  rt.timerIsCountdown = false;
  rt.timerTargetMs    = 300000UL; // Default countdown 5 menit

  loadConfig(cfg);

  // Pulihkan state cepat dari RTC RAM jika bangun dari Deep Sleep
  if (rtcState.magic == RTC_MAGIC) {
    cfg.activeMode      = (rtcState.activeMode < MODE_COUNT) ? rtcState.activeMode : MODE_CLOCK;
    cfg.rotation        = rtcState.rotation & 0x03;
    cfg.brightness      = constrain(rtcState.brightness, 1, 100);
    cfg.brightPresetIdx = rtcState.brightPresetIdx % 3;
    cfg.autoCycle       = rtcState.autoCycle ? 1 : 0;
    rt.clockValid       = (rtcState.clockValid != 0) && (time(nullptr) >= 100000L);
  } else {
    rt.clockValid = (time(nullptr) >= 100000L);
    syncRtcFromCfg();
  }

  // Konfigurasi ADC GPIO 0 khusus pembagi 2x 300k ohm
  pinMode(BAT_PIN, INPUT);
  gpio_set_pull_mode((gpio_num_t)BAT_PIN, GPIO_FLOATING);
  analogSetPinAttenuation(BAT_PIN, ADC_11db);
  readBattery();

  // Mount LittleFS & scan daftar video
  videoMountFS();
  videoScanFiles();

  // Wi-Fi AP mulai dalam kondisi OFF untuk hemat baterai
  WiFi.mode(WIFI_OFF);
  setupWebRoutes();

  // Init layar & animasi boot sweep
  displayInit();
  displayBootFX();

  uint32_t nowMs        = millis();
  lastBatReadMs         = nowMs;
  lastHistMs            = nowMs;
  lastRenderMs          = nowMs;
  rt.lastCycleMs        = nowMs;
  rt.lastUserActivityMs = nowMs;

  if (cfg.activeMode == MODE_VIDEO) {
    videoResetView();
  }
}

void loop() {
  uint32_t nowMs = millis();

  handleButton(nowMs);
  nowMs = millis();

  if (rt.wifiOn) {
    server.handleClient();
    nowMs = millis();
    if (!rt.uploading && cfg.wifiAutoOffMin > 0) {
      if ((int32_t)(nowMs - rt.lastWifiActivityMs) >= (int32_t)((uint32_t)cfg.wifiAutoOffMin * 60000UL)) {
        setWifiState(false, true);
      }
    }
  }

  processPendingAction(nowMs);
  nowMs = millis();

  // Kadaluarsa popup kilat
  if (rt.popupActive && (int32_t)(nowMs - rt.popupUntilMs) >= 0) {
    rt.popupActive = false;
  }

  // Notifikasi saat countdown timer selesai
  if (rt.timerRunning && rt.timerIsCountdown && getTimerDisplayMs(nowMs) == 0) {
    rt.timerRunning   = false;
    rt.timerElapsedMs = rt.timerTargetMs;
    triggerPopup("TIMER SELESAI!", 4);
  }

  // Pembacaan tegangan baterai tiap 1 detik
  if ((int32_t)(nowMs - lastBatReadMs) >= (int32_t)BAT_READ_INT_MS) {
    lastBatReadMs = nowMs;
    readBattery();
  }

  // Rekam 1 titik sparkline tiap 15 detik
  if ((int32_t)(nowMs - lastHistMs) >= (int32_t)VOLT_HIST_INT_MS) {
    lastHistMs = nowMs;
    pushVoltHist(rt.batVolt);
  }

  // Auto-Cycle Slideshow (pause saat Wi-Fi upload atau tombol ditahan)
  if (cfg.autoCycle && !rt.uploading && rt.holdFeedback == 0) {
    int32_t iv = (int32_t)((uint32_t)max((uint16_t)5, cfg.autoCycleSec) * 1000UL);
    if ((int32_t)(nowMs - rt.lastCycleMs) >= iv) {
      uint8_t nxt = nextEnabledMode(cfg.activeMode);
      if (nxt != cfg.activeMode) switchMode(nxt);
      else rt.lastCycleMs = nowMs;
    }
  }

  // Auto-Sleep saat layar menganggur (tidak aktif bila Wi-Fi ON / upload)
  if (cfg.autoSleepMin > 0 && !rt.wifiOn && !rt.uploading) {
    if ((int32_t)(nowMs - rt.lastUserActivityMs) >= (int32_t)((uint32_t)cfg.autoSleepMin * 60000UL)) {
      enterDeepSleep(true);
    }
  }

  // Render tampilan
  if (cfg.activeMode == MODE_VIDEO) {
    videoUpdate(nowMs);
  } else {
    uint32_t frameInt = rt.uploading ? 180UL : 40UL; // ~25 FPS normal, ringan saat upload
    if ((int32_t)(nowMs - lastRenderMs) >= (int32_t)frameInt) {
      lastRenderMs = nowMs;
      renderFrame(drawActiveMode, nowMs, cfg.activeMode != MODE_CLOCK || cfg.clockStyle != CLK_NIGHT);
    }
  }
}
