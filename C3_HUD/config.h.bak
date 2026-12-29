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
  if (!
