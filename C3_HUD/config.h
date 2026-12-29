#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

// ===================== VERSI & IDENTITAS =====================
#define FW_VERSION        "1.0.0"
#define CFG_MAGIC         0xC3114F01UL
#define CFG_VERSION       1
#define RTC_MAGIC         0xC3114B77UL
#define NVS_NAMESPACE     "c3hud"

#define DEFAULT_AP_SSID   "C3-HUD"
#define DEFAULT_AP_PASS   "12345678"

// ===================== PINOUT (BEBAS GPIO 2, 8, 9) =====================
#define BAT_PIN           0     // ADC1_CH0 <- pembagi tegangan 2x 300k ohm
#define BLK_PIN           1     // Backlight IPS ST7789 (PWM)
#define TFT_DC            3     // Data/Command ST7789
#define TFT_SCLK          4     // SPI2 SCK
#define BTN_PIN           5     // Tactile switch ke GND (wake-up GPIO 0-5)
#define TFT_MOSI          6     // SPI2 MOSI
#define TFT_CS            7     // SPI2 CS
#define TFT_RST           10    // Reset ST7789
#define TFT_MISO          -1    // Tidak dipakai

// ===================== DIMENSI LAYAR =====================
#define PANEL_SHORT       135
#define PANEL_LONG        240

// ===================== TIMING TOMBOL =====================
#define BTN_DEBOUNCE_MS       40UL
#define BTN_CLICK_GAP_MS      380UL   // Jeda antar klik (1x - 5x)
#define BTN_HOLD_SLEEP_MS     1800UL  // Tahan >= 1.8 dtk (lepas) -> Deep Sleep
#define BTN_HOLD_RESET_MS     7000UL  // Tahan >= 7.0 dtk (lepas) -> Reset Wi-Fi AP
#define BTN_HOLD_WAKE_MS      1200UL  // Tahan >= 1.2 dtk saat bangun

// ===================== KONSTANTA BATERAI =====================
#define VOLT_HIST_LEN     48          // Jumlah titik grafik sparkline
#define VOLT_HIST_INT_MS  15000UL     // Rekam 1 titik tiap 15 dtk (~12 menit)
#define BAT_READ_INT_MS   1000UL      // Baca ADC tiap 1 detik

// Preset 3 tingkat kecerahan saat 3x klik (%)
static const uint8_t BRIGHT_PRESETS[3] = { 15, 50, 100 };

// ===================== ENUMERASI MODE & GAYA =====================
enum ModeId : uint8_t {
  MODE_CLOCK   = 0,  // Jam Keren (4 style)
  MODE_BATT    = 1,  // HUD Persentase Baterai + sparkline
  MODE_VIDEO   = 2,  // Animasi / Video MJPEG (LittleFS)
  MODE_TEXT    = 3,  // Custom Teks & Running Text (2 baris)
  MODE_REACTOR = 4,  // Arc Reactor / Mecha Core
  MODE_EQ      = 5,  // Cyber Equalizer + jam/baterai
  MODE_BADGE   = 6,  // Badge / Nickname Plate + laser border
  MODE_TIMER   = 7,  // Mini Stopwatch / Countdown Timer
  MODE_COUNT   = 8
};

enum ClockStyle : uint8_t {
  CLK_DIGITAL = 0,   // Cyber Neon Digital
  CLK_SPLIT   = 1,   // Tactical Split Desk
  CLK_ANALOG  = 2,   // Analog Mecha
  CLK_NIGHT   = 3,   // Night Dim Stealth
  CLK_COUNT   = 4
};

enum TextStyle : uint8_t {
  TXT_SCROLL     = 0,
  TXT_STATIC     = 1,
  TXT_TYPEWRITER = 2,
  TXT_GLITCH     = 3,
  TXT_RAINBOW    = 4,
  TXT_COUNT      = 5
};

enum BgStyle : uint8_t {
  BG_BLACK     = 0,
  BG_GRID      = 1,  // Synthwave Grid
  BG_MATRIX    = 2,  // Matrix Rain
  BG_STARFIELD = 3,  // Starfield partikel
  BG_COUNT     = 4
};

enum ThemePreset : uint8_t {
  THEME_CYBER   = 0,
  THEME_ROG     = 1,
  THEME_MATRIX  = 2,
  THEME_AMBER   = 3,
  THEME_GOLD    = 4,
  THEME_ICE     = 5,
  THEME_RAINBOW = 6,
  THEME_COUNT   = 7
};

// ===================== STRUCT KONFIGURASI (NVS) =====================
struct AppConfig {
  uint32_t magic;
  uint16_t version;

  // Tampilan & Rotasi
  uint8_t  rotation;          // 0=Portrait, 1=Landscape, 2=Port Flip, 3=Land Flip
  uint8_t  rotMode;           // 0=2 arah (1<->0), 1=4 arah (0->1->2->3)
  uint8_t  invertDisplay;     // 1=Invert ON (umumnya panel ST7789 IPS)
  uint8_t  brightness;        // 1..100 (%)
  uint8_t  brightPresetIdx;   // 0..2
  uint8_t  activeMode;        // 0..MODE_COUNT-1
  uint8_t  modeMask;          // Bitmask mode yang ikut rotasi tombol
  uint8_t  autoCycle;         // 0=Off, 1=On
  uint16_t autoCycleSec;      // 5..300 detik
  uint8_t  bgStyle;           // BgStyle
  uint8_t  btn5Action;        // 0=Lompat ke HUD Baterai, 1=Toggle Auto-Cycle
  uint8_t  transFx;           // 0=Off, 1=Wipe/Glitch transition
  uint8_t  uiDarkMode;        // 0=Normal (Terang/Neon), 1=Dark / Night Style

  // Tema & Warna (0xRRGGBB)
  uint8_t  themePreset;       // 0..6
  uint8_t  rainbowMode;       // 0=Static color, 1=RGB cycling
  uint32_t colPrimary;
  uint32_t colSecondary;
  uint32_t colClock;
  uint32_t colText;
  uint32_t colBg;

  // Jam & Timer
  uint8_t  clockStyle;        // ClockStyle
  uint8_t  clock24h;          // 1=24 jam, 0=12 jam
  uint8_t  showSeconds;       // 1=Ya
  uint8_t  showDate;          // 1=Ya
  uint8_t  showDay;           // 1=Ya
  int8_t   tzOffsetHours;     // Default 7 (WIB)
  uint8_t  ntpEnabled;        // 0=Off, 1=Sync via STA Hotspot opsional
  char     staSsid[33];
  char     staPass[65];

  // Teks & Badge
  char     textMain[48];
  char     textSub[48];
  uint8_t  textStyle;         // TextStyle
  uint8_t  textSize;          // 1..3
  uint8_t  scrollSpeed;       // 1..10
  uint8_t  popupSec;          // 2..15 detik
  char     badgeNick[24];
  char     badgeMotto[36];
  char     badgeTag[18];

  // Video MJPEG (LittleFS)
  char     videoFile[40];     // Nama file aktif (mis. "/anim.mjpeg")
  uint8_t  videoMode;         // 0=Loop 1 file, 1=Playlist
  uint8_t  videoFps;          // 5..30
  uint8_t  videoOverlay;      // bit0=Baterai%, bit1=Jam (0..3)
  uint8_t  autoPauseUpload;   // 1=Pause render video saat upload

  // Baterai & Sistem
  float    r1Ohm;             // Default 300000.0
  float    r2Ohm;             // Default 300000.0
  float    calFactor;         // Pengali kalibrasi multimeter
  float    vMin;              // Default 3.30
  float    vMax;              // Default 4.20
  uint8_t  lowBatPct;         // Default 15%
  uint8_t  lowBatBlink;       // 1=Kedip merah saat low-bat
  uint8_t  showAdcMv;         // 1=Tampilkan raw ADC mV di HUD

  // Wi-Fi AP & Daya
  char     apSsid[33];
  char     apPass[65];
  uint8_t  wifiAutoOffMin;    // 0=Manual, selain itu menit (1/3/5/10)
  uint16_t autoSleepMin;      // 0=Off, selain itu menit
};

// ===================== STATE CEPAT (RTC RAM, TAHAN DEEP SLEEP) =====================
struct RtcState {
  uint32_t magic;
  uint8_t  activeMode;
  uint8_t  rotation;
  uint8_t  brightness;
  uint8_t  brightPresetIdx;
  uint8_t  autoCycle;
  uint8_t  clockValid;
  int64_t  savedEpoch;
};

// ===================== STATE RUNTIME (RAM) =====================
struct RuntimeState {
  // Baterai
  float    batAdcMv;
  float    batVolt;
  float    batVoltRef;        // Referensi tren charging/discharging
  int      batPct;
  bool     batInit;
  bool     isCharging;
  int8_t   chargeTrendCnt;    // Histeresis anti kedip palsu
  float    chipTempC;
  float    voltHist[VOLT_HIST_LEN];
  uint8_t  voltHistCount;
  uint8_t  voltHistIdx;

  // Wi-Fi & Upload
  bool     wifiOn;
  bool     uploading;
  uint32_t lastWifiActivityMs;
  uint32_t lastUserActivityMs;
  uint32_t lastCycleMs;
  bool     ntpSynced;

  // Popup Kilat
  bool     popupActive;
  char     popupMsg[48];
  uint32_t popupUntilMs;

  // Transisi & Hold Indikator
  uint8_t  prevMode;
  bool     transActive;
  uint32_t transStartMs;
  uint8_t  holdFeedback;      // 0=None, 1=Sleep ready, 2=Reset Wi-Fi ready

  // Stopwatch / Countdown Timer
  bool     timerRunning;
  bool     timerIsCountdown;  // false=Stopwatch, true=Countdown
  uint32_t timerStartMs;
  uint32_t timerElapsedMs;
  uint32_t timerTargetMs;     // Default 5 menit untuk countdown

  // Video info
  uint8_t  videoCount;
  uint16_t videoFpsActual;
  bool     videoErr;
  char     currentPlaying[40];

  // Time sync flag
  bool     clockValid;
};

// Didefinisikan di C3_HUD.ino
extern AppConfig    cfg;
extern RtcState     rtcState;
extern RuntimeState rt;

// ===================== HELPER STRING & JSON =====================
inline void safeStrCopy(char* dst, size_t dstSize, const char* src) {
  if (!dst || dstSize == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  strncpy(dst, src, dstSize - 1);
  dst[dstSize - 1] = '\0';
}

inline String jsonEscape(const char* src) {
  String out;
  if (!src) return out;
  for (size_t i = 0; src[i] != '\0'; i++) {
    char c = src[i];
    if (c == '\\' || c == '"') { out += '\\'; out += c; }
    else if (c == '\n') out += "\\n";
    else if (c == '\r') out += "\\r";
    else if (c == '\t') out += "\\t";
    else if ((uint8_t)c >= 0x20) out += c;
  }
  return out;
}

// ===================== HELPER WARNA RGB565 =====================
inline uint16_t rgb888to565(uint32_t rgb) {
  uint8_t r = (rgb >> 16) & 0xFF;
  uint8_t g = (rgb >> 8)  & 0xFF;
  uint8_t b = rgb & 0xFF;
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

inline uint16_t dim565(uint16_t c, uint8_t scale) {
  uint32_t r = ((c >> 11) & 0x1F) * scale >> 8;
  uint32_t g = ((c >> 5)  & 0x3F) * scale >> 8;
  uint32_t b = ( c        & 0x1F) * scale >> 8;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

inline uint16_t lerp565(uint16_t c1, uint16_t c2, uint8_t t) {
  uint8_t inv = 255 - t;
  uint32_t r = (((c1 >> 11) & 0x1F) * inv + ((c2 >> 11) & 0x1F) * t) >> 8;
  uint32_t g = (((c1 >> 5)  & 0x3F) * inv + ((c2 >> 5)  & 0x3F) * t) >> 8;
  uint32_t b = (( c1        & 0x1F) * inv + ( c2        & 0x1F) * t) >> 8;
  return (uint16_t)((r << 11) | (g << 5) | b);
}

inline uint16_t hsvTo565(uint16_t h, uint8_t s, uint8_t v) {
  h %= 360;
  uint8_t region = h / 60;
  uint8_t rem = (uint8_t)((h % 60) * 255 / 60);
  uint8_t p = (uint8_t)((v * (255 - s)) >> 8);
  uint8_t q = (uint8_t)((v * (255 - ((s * rem) >> 8))) >> 8);
  uint8_t t = (uint8_t)((v * (255 - ((s * (255 - rem)) >> 8))) >> 8);
  uint8_t r = 0, g = 0, b = 0;
  switch (region) {
    case 0: r = v; g = t; b = p; break;
    case 1: r = q; g = v; b = p; break;
    case 2: r = p; g = v; b = t; break;
    case 3: r = p; g = q; b = v; break;
    case 4: r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
  }
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// ===================== PRESET TEMA =====================
inline void applyThemePreset(AppConfig& c, uint8_t idx) {
  c.themePreset = (idx < THEME_COUNT) ? idx : 0;
  c.rainbowMode = 0;
  switch (c.themePreset) {
    case THEME_CYBER:
      c.colPrimary   = 0x00F0FF; c.colSecondary = 0xFF00AA;
      c.colClock     = 0xFFFFFF; c.colText      = 0xE0F8FF; c.colBg = 0x04070D;
      break;
    case THEME_ROG:
      c.colPrimary   = 0xFF1A35; c.colSecondary = 0xFF6B00;
      c.colClock     = 0xFFFFFF; c.colText      = 0xFFE6E9; c.colBg = 0x080305;
      break;
    case THEME_MATRIX:
      c.colPrimary   = 0x00FF66; c.colSecondary = 0x009944;
      c.colClock     = 0xB8FFD6; c.colText      = 0x00FF66; c.colBg = 0x000803;
      break;
    case THEME_AMBER:
      c.colPrimary   = 0xFFAA00; c.colSecondary = 0xFF5500;
      c.colClock     = 0xFFD27A; c.colText      = 0xFFBB33; c.colBg = 0x0A0500;
      break;
    case THEME_GOLD:
      c.colPrimary   = 0xFFD700; c.colSecondary = 0xFF9900;
      c.colClock     = 0xFFF4C2; c.colText      = 0xFFE066; c.colBg = 0x090702;
      break;
    case THEME_ICE:
      c.colPrimary   = 0xE6F4FF; c.colSecondary = 0x4DA6FF;
      c.colClock     = 0xFFFFFF; c.colText      = 0xD8F0FF; c.colBg = 0x05080D;
      break;
    case THEME_RAINBOW:
      c.colPrimary   = 0x00F0FF; c.colSecondary = 0xFF00AA;
      c.colClock     = 0xFFFFFF; c.colText      = 0xFFFFFF; c.colBg = 0x030306;
      c.rainbowMode  = 1;
      break;
  }
}

// ===================== DEFAULT & VALIDASI KONFIGURASI =====================
inline void setDefaultConfig(AppConfig& c) {
  memset(&c, 0, sizeof(AppConfig));
  c.magic           = CFG_MAGIC;
  c.version         = CFG_VERSION;

  c.rotation        = 1;          // Default Landscape 240x135
  c.rotMode         = 0;          // 0=2 arah (1<->0), 1=4 arah
  c.invertDisplay   = 1;          // ST7789 IPS umumnya invert ON
  c.brightness      = 80;
  c.brightPresetIdx = 2;
  c.activeMode      = MODE_CLOCK;
  c.modeMask        = 0xFF;       // Semua 8 mode aktif di rotasi tombol
  c.autoCycle       = 0;
  c.autoCycleSec    = 20;
  c.bgStyle         = BG_GRID;
  c.btn5Action      = 0;          // 0=Lompat ke HUD Baterai
  c.transFx         = 1;
  c.uiDarkMode      = 1;          // Default langsung Dark / Night Style

  applyThemePreset(c, THEME_CYBER);

  c.clockStyle      = CLK_DIGITAL;
  c.clock24h        = 1;
  c.showSeconds     = 1;
  c.showDate        = 1;
  c.showDay         = 1;
  c.tzOffsetHours   = 7;          // WIB (UTC+7)
  c.ntpEnabled      = 0;
  safeStrCopy(c.staSsid, sizeof(c.staSsid), "");
  safeStrCopy(c.staPass, sizeof(c.staPass), "");

  safeStrCopy(c.textMain,   sizeof(c.textMain),   "C3-HUD ONLINE");
  safeStrCopy(c.textSub,    sizeof(c.textSub),    "READY TO PLAY");
  c.textStyle       = TXT_SCROLL;
  c.textSize        = 2;
  c.scrollSpeed     = 4;
  c.popupSec        = 4;
  safeStrCopy(c.badgeNick,  sizeof(c.badgeNick),  "ANDYY");
  safeStrCopy(c.badgeMotto, sizeof(c.badgeMotto), "CUSTOM POWER HUD");
  safeStrCopy(c.badgeTag,   sizeof(c.badgeTag),   "GAMING");

  safeStrCopy(c.videoFile,  sizeof(c.videoFile),  "");
  c.videoMode       = 1;          // Playlist otomatis
  c.videoFps        = 18;
  c.videoOverlay    = 3;          // Tampilkan baterai% + jam
  c.autoPauseUpload = 1;

  c.r1Ohm           = 300000.0f;  // 2x 300k ohm
  c.r2Ohm           = 300000.0f;
  c.calFactor       = 1.00f;
  c.vMin            = 3.30f;
  c.vMax            = 4.20f;
  c.lowBatPct       = 15;
  c.lowBatBlink     = 1;
  c.showAdcMv       = 1;

  safeStrCopy(c.apSsid, sizeof(c.apSsid), DEFAULT_AP_SSID);
  safeStrCopy(c.apPass, sizeof(c.apPass), DEFAULT_AP_PASS);
  c.wifiAutoOffMin  = 3;
  c.autoSleepMin    = 0;
}

inline void sanitizeConfig(AppConfig& c) {
  c.rotation &= 0x03;
  if (c.rotMode > 1) c.rotMode = 0;
  if (c.brightness < 1) c.brightness = 1;
  if (c.brightness > 100) c.brightness = 100;
  if (c.brightPresetIdx > 2) c.brightPresetIdx = 2;
  if (c.activeMode >= MODE_COUNT) c.activeMode = MODE_CLOCK;
  if (c.modeMask == 0) c.modeMask = 0xFF;
  if (c.autoCycleSec < 5) c.autoCycleSec = 5;
  if (c.autoCycleSec > 300) c.autoCycleSec = 300;
  if (c.bgStyle >= BG_COUNT) c.bgStyle = BG_BLACK;
  if (c.uiDarkMode > 1) c.uiDarkMode = 1;
  if (c.clockStyle >= CLK_COUNT) c.clockStyle = CLK_DIGITAL;
  if (c.textStyle >= TXT_COUNT) c.textStyle = TXT_SCROLL;
  if (c.textSize < 1 || c.textSize > 3) c.textSize = 2;
  if (c.scrollSpeed < 1 || c.scrollSpeed > 10) c.scrollSpeed = 4;
  if (c.popupSec < 2 || c.popupSec > 15) c.popupSec = 4;
  if (c.videoFps < 5) c.videoFps = 5;
  if (c.videoFps > 30) c.videoFps = 30;
  if (c.videoMode > 1) c.videoMode = 1;
  c.videoOverlay &= 0x03;
  if (c.r1Ohm < 1000.0f) c.r1Ohm = 300000.0f;
  if (c.r2Ohm < 1000.0f) c.r2Ohm = 300000.0f;
  if (c.calFactor < 0.50f || c.calFactor > 1.50f) c.calFactor = 1.00f;
  if (c.vMin < 2.80f || c.vMin > 3.90f) c.vMin = 3.30f;
  if (c.vMax < 3.95f || c.vMax > 4.40f) c.vMax = 4.20f;
  if (c.lowBatPct > 50) c.lowBatPct = 15;
  if (strlen(c.apSsid) == 0) safeStrCopy(c.apSsid, sizeof(c.apSsid), DEFAULT_AP_SSID);
  size_t pwLen = strlen(c.apPass);
  if (pwLen > 0 && pwLen < 8) safeStrCopy(c.apPass, sizeof(c.apPass), DEFAULT_AP_PASS);
  if (c.tzOffsetHours < -12 || c.tzOffsetHours > 14) c.tzOffsetHours = 7;
}

// ===================== SIMPAN & MUAT NVS =====================
inline bool saveConfig(const AppConfig& c) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, false)) return false;
  size_t written = prefs.putBytes("cfg", &c, sizeof(AppConfig));
  prefs.end();
  return (written == sizeof(AppConfig));
}

inline void loadConfig(AppConfig& c) {
  Preferences prefs;
  if (!prefs.begin(NVS_NAMESPACE, true)) {
    setDefaultConfig(c);
    return;
  }
  size_t len = prefs.getBytesLength("cfg");
  bool ok = false;
  if (len == sizeof(AppConfig)) {
    prefs.getBytes("cfg", &c, sizeof(AppConfig));
    if (c.magic == CFG_MAGIC && c.version == CFG_VERSION) ok = true;
  }
  prefs.end();
  if (!ok) {
    setDefaultConfig(c);
    saveConfig(c);
  } else {
    sanitizeConfig(c);
  }
}

inline void resetWifiCredentials(AppConfig& c) {
  safeStrCopy(c.apSsid, sizeof(c.apSsid), DEFAULT_AP_SSID);
  safeStrCopy(c.apPass, sizeof(c.apPass), DEFAULT_AP_PASS);
  saveConfig(c);
}

inline String configToJson(const AppConfig& c) {
  String s;
  s.reserve(1024);
  s += "{";
  s += "\"rotation\":" + String(c.rotation);
  s += ",\"rotMode\":" + String(c.rotMode);
  s += ",\"invertDisplay\":" + String(c.invertDisplay);
  s += ",\"brightness\":" + String(c.brightness);
  s += ",\"activeMode\":" + String(c.activeMode);
  s += ",\"modeMask\":" + String(c.modeMask);
  s += ",\"autoCycle\":" + String(c.autoCycle);
  s += ",\"autoCycleSec\":" + String(c.autoCycleSec);
  s += ",\"bgStyle\":" + String(c.bgStyle);
  s += ",\"btn5Action\":" + String(c.btn5Action);
  s += ",\"transFx\":" + String(c.transFx);
  s += ",\"uiDarkMode\":" + String(c.uiDarkMode);
  s += ",\"themePreset\":" + String(c.themePreset);
  s += ",\"rainbowMode\":" + String(c.rainbowMode);
  char hx[10];
  snprintf(hx, sizeof(hx), "#%06lX", (unsigned long)(c.colPrimary & 0xFFFFFF));   s += ",\"colPrimary\":\"" + String(hx) + "\"";
  snprintf(hx, sizeof(hx), "#%06lX", (unsigned long)(c.colSecondary & 0xFFFFFF)); s += ",\"colSecondary\":\"" + String(hx) + "\"";
  snprintf(hx, sizeof(hx), "#%06lX", (unsigned long)(c.colClock & 0xFFFFFF));     s += ",\"colClock\":\"" + String(hx) + "\"";
  snprintf(hx, sizeof(hx), "#%06lX", (unsigned long)(c.colText & 0xFFFFFF));      s += ",\"colText\":\"" + String(hx) + "\"";
  snprintf(hx, sizeof(hx), "#%06lX", (unsigned long)(c.colBg & 0xFFFFFF));        s += ",\"colBg\":\"" + String(hx) + "\"";
  s += ",\"clockStyle\":" + String(c.clockStyle);
  s += ",\"clock24h\":" + String(c.clock24h);
  s += ",\"showSeconds\":" + String(c.showSeconds);
  s += ",\"showDate\":" + String(c.showDate);
  s += ",\"showDay\":" + String(c.showDay);
  s += ",\"tzOffsetHours\":" + String(c.tzOffsetHours);
  s += ",\"ntpEnabled\":" + String(c.ntpEnabled);
  s += ",\"staSsid\":\"" + jsonEscape(c.staSsid) + "\"";
  s += ",\"textMain\":\"" + jsonEscape(c.textMain) + "\"";
  s += ",\"textSub\":\"" + jsonEscape(c.textSub) + "\"";
  s += ",\"textStyle\":" + String(c.textStyle);
  s += ",\"textSize\":" + String(c.textSize);
  s += ",\"scrollSpeed\":" + String(c.scrollSpeed);
  s += ",\"popupSec\":" + String(c.popupSec);
  s += ",\"badgeNick\":\"" + jsonEscape(c.badgeNick) + "\"";
  s += ",\"badgeMotto\":\"" + jsonEscape(c.badgeMotto) + "\"";
  s += ",\"badgeTag\":\"" + jsonEscape(c.badgeTag) + "\"";
  s += ",\"videoFile\":\"" + jsonEscape(c.videoFile) + "\"";
  s += ",\"videoMode\":" + String(c.videoMode);
  s += ",\"videoFps\":" + String(c.videoFps);
  s += ",\"videoOverlay\":" + String(c.videoOverlay);
  s += ",\"autoPauseUpload\":" + String(c.autoPauseUpload);
  s += ",\"r1Ohm\":" + String(c.r1Ohm, 0);
  s += ",\"r2Ohm\":" + String(c.r2Ohm, 0);
  s += ",\"calFactor\":" + String(c.calFactor, 4);
  s += ",\"vMin\":" + String(c.vMin, 2);
  s += ",\"vMax\":" + String(c.vMax, 2);
  s += ",\"lowBatPct\":" + String(c.lowBatPct);
  s += ",\"lowBatBlink\":" + String(c.lowBatBlink);
  s += ",\"showAdcMv\":" + String(c.showAdcMv);
  s += ",\"apSsid\":\"" + jsonEscape(c.apSsid) + "\"";
  s += ",\"wifiAutoOffMin\":" + String(c.wifiAutoOffMin);
  s += ",\"autoSleepMin\":" + String(c.autoSleepMin);
  s += "}";
  return s;
}
