#pragma once

#include <LovyanGFX.hpp>
#include <math.h>
#include <time.h>
#include "config.h"

// ===================== DRIVER ST7789 1.14" (LOVYANGFX) =====================
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 _panel;
  lgfx::Bus_SPI      _bus;
public:
  LGFX() {
    {
      auto c = _bus.config();
      c.spi_host    = SPI2_HOST;
      c.spi_mode    = 0;          // Jika panel blank, coba ubah ke 3
      c.freq_write  = 40000000;   // Aman di kabel jumper; bisa 60000000 jika pendek
      c.freq_read   = 16000000;
      c.spi_3wire   = true;
      c.use_lock    = true;
      c.dma_channel = SPI_DMA_CH_AUTO;
      c.pin_sclk    = TFT_SCLK;
      c.pin_mosi    = TFT_MOSI;
      c.pin_miso    = TFT_MISO;
      c.pin_dc      = TFT_DC;
      _bus.config(c);
      _panel.setBus(&_bus);
    }
    {
      auto c = _panel.config();
      c.pin_cs           = TFT_CS;
      c.pin_rst          = TFT_RST;
      c.pin_busy         = -1;
      c.memory_width     = 240;
      c.memory_height    = 320;
      c.panel_width      = PANEL_SHORT;  // 135
      c.panel_height     = PANEL_LONG;   // 240
      c.offset_x         = 52;
      c.offset_y         = 40;
      c.offset_rotation  = 0;
      c.dummy_read_pixel = 8;
      c.dummy_read_bits  = 1;
      c.readable         = false;
      c.invert           = true;
      c.rgb_order        = false;
      c.dlen_16bit       = false;
      c.bus_shared       = false;
      _panel.config(c);
    }
    setPanel(&_panel);
  }
};

static LGFX        tft;
static LGFX_Sprite strip(&tft);

static int  scrW   = PANEL_LONG;
static int  scrH   = PANEL_SHORT;
static int  stripH = 27;
static bool isLand = true;

// ===================== PALET WARNA DINAMIS (RGB565) =====================
struct ThemePalette {
  uint16_t primary;
  uint16_t secondary;
  uint16_t clockCol;
  uint16_t textCol;
  uint16_t bg;
  uint16_t dimP;
  uint16_t dimS;
  uint16_t gridCol;
  uint16_t batCol;
  uint16_t warnCol;
  uint16_t white;
  uint16_t muted;
  bool     lowAlert;
  uint16_t baseHue;
};

inline ThemePalette buildPalette(uint32_t nowMs) {
  ThemePalette p;
  p.baseHue = (uint16_t)((nowMs / 18UL) % 360UL);
  if (cfg.rainbowMode) {
    p.primary   = hsvTo565(p.baseHue, 240, cfg.uiDarkMode ? 185 : 255);
    p.secondary = hsvTo565((p.baseHue + 135) % 360, 240, cfg.uiDarkMode ? 165 : 255);
    p.clockCol  = cfg.uiDarkMode ? rgb888to565(0xB8C4D0) : 0xFFFF;
    p.textCol   = hsvTo565((p.baseHue + 40) % 360, 90, cfg.uiDarkMode ? 185 : 255);
  } else {
    p.primary   = rgb888to565(cfg.colPrimary);
    p.secondary = rgb888to565(cfg.colSecondary);
    p.clockCol  = rgb888to565(cfg.colClock);
    p.textCol   = rgb888to565(cfg.colText);
    if (cfg.uiDarkMode) {
      // Dark / Night Style: aksen tetap warna tema, tapi lebih kalem & elegan
      p.primary   = dim565(p.primary,   165);
      p.secondary = dim565(p.secondary, 150);
      p.clockCol  = dim565(p.clockCol,  195);
      p.textCol   = dim565(p.textCol,   170);
    }
  }
  p.bg      = cfg.uiDarkMode ? 0x0000 : rgb888to565(cfg.colBg);
  p.dimP    = dim565(p.primary,   cfg.uiDarkMode ? 65 : 90);
  p.dimS    = dim565(p.secondary, cfg.uiDarkMode ? 65 : 90);
  p.gridCol = lerp565(p.bg, p.primary, cfg.uiDarkMode ? 32 : 52);
  p.white   = cfg.uiDarkMode ? rgb888to565(0xB8C2CC) : 0xFFFF;
  p.muted   = lerp565(p.bg, 0x9CF3, cfg.uiDarkMode ? 105 : 140);
  p.warnCol = cfg.uiDarkMode ? rgb888to565(0xCC2233) : rgb888to565(0xFF2A3D);

  p.lowAlert = (rt.batPct <= cfg.lowBatPct) && cfg.lowBatBlink && ((nowMs / 350UL) & 1);
  if (rt.batPct <= cfg.lowBatPct) {
    p.batCol = p.lowAlert ? p.warnCol : rgb888to565(cfg.uiDarkMode ? 0xBB3A22 : 0xFF5533);
  } else if (rt.batPct <= 40) {
    p.batCol = rgb888to565(cfg.uiDarkMode ? 0xB88600 : 0xFFBB00);
  } else {
    p.batCol = rgb888to565(cfg.uiDarkMode ? 0x00AA62 : 0x00F08A);
  }
  return p;
}

// ===================== WRAPPER STRIP CANVAS 16-BIT =====================
class StripSurface {
public:
  LGFX_Sprite* sp;
  int oy;
  int w;
  int sh;

  StripSurface(LGFX_Sprite* s, int yOff, int width, int stripHeight)
    : sp(s), oy(yOff), w(width), sh(stripHeight) {}

  inline bool hitsY(int y0, int y1) const {
    return !(y1 < oy || y0 >= oy + sh);
  }

  inline void fillScreen(uint16_t c) { sp->fillScreen(c); }
  inline void drawPixel(int x, int y, uint16_t c) {
    int ly = y - oy;
    if (ly >= 0 && ly < sh && x >= 0 && x < w) sp->drawPixel(x, ly, c);
  }
  inline void drawHLine(int x, int y, int len, uint16_t c) {
    int ly = y - oy;
    if (ly >= 0 && ly < sh) sp->drawFastHLine(x, ly, len, c);
  }
  inline void drawVLine(int x, int y, int len, uint16_t c) {
    if (!hitsY(y, y + len)) return;
    sp->drawFastVLine(x, y - oy, len, c);
  }
  inline void drawLine(int x0, int y0, int x1, int y1, uint16_t c) {
    int mn = (y0 < y1) ? y0 : y1;
    int mx = (y0 > y1) ? y0 : y1;
    if (!hitsY(mn - 1, mx + 1)) return;
    sp->drawLine(x0, y0 - oy, x1, y1 - oy, c);
  }
  inline void fillRect(int x, int y, int rw, int rh, uint16_t c) {
    if (rw <= 0 || rh <= 0 || !hitsY(y, y + rh - 1)) return;
    sp->fillRect(x, y - oy, rw, rh, c);
  }
  inline void drawRect(int x, int y, int rw, int rh, uint16_t c) {
    if (rw <= 0 || rh <= 0 || !hitsY(y, y + rh - 1)) return;
    sp->drawRect(x, y - oy, rw, rh, c);
  }
  inline void fillRoundRect(int x, int y, int rw, int rh, int r, uint16_t c) {
    if (rw <= 0 || rh <= 0 || !hitsY(y, y + rh - 1)) return;
    sp->fillRoundRect(x, y - oy, rw, rh, r, c);
  }
  inline void drawRoundRect(int x, int y, int rw, int rh, int r, uint16_t c) {
    if (rw <= 0 || rh <= 0 || !hitsY(y, y + rh - 1)) return;
    sp->drawRoundRect(x, y - oy, rw, rh, r, c);
  }
  inline void drawCircle(int cx, int cy, int r, uint16_t c) {
    if (!hitsY(cy - r, cy + r)) return;
    sp->drawCircle(cx, cy - oy, r, c);
  }
  inline void fillCircle(int cx, int cy, int r, uint16_t c) {
    if (!hitsY(cy - r, cy + r)) return;
    sp->fillCircle(cx, cy - oy, r, c);
  }
  inline void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
    int mn = min(y0, min(y1, y2));
    int mx = max(y0, max(y1, y2));
    if (!hitsY(mn, mx)) return;
    sp->fillTriangle(x0, y0 - oy, x1, y1 - oy, x2, y2 - oy, c);
  }
  inline void fillArc(int cx, int cy, int r0, int r1, float a0, float a1, uint16_t c) {
    int rm = (r0 > r1) ? r0 : r1;
    if (!hitsY(cy - rm, cy + rm)) return;
    sp->fillArc(cx, cy - oy, r0, r1, a0, a1, c);
  }

  // Gradien vertikal mulus (per baris dalam strip)
  void fillVGrad(int x, int y, int rw, int rh, uint16_t topCol, uint16_t botCol) {
    if (rw <= 0 || rh <= 0 || !hitsY(y, y + rh - 1)) return;
    int ys = max(y, oy);
    int ye = min(y + rh - 1, oy + sh - 1);
    int denom = (rh > 1) ? (rh - 1) : 1;
    for (int yy = ys; yy <= ye; yy++) {
      uint8_t t = (uint8_t)(((yy - y) * 255) / denom);
      sp->drawFastHLine(x, yy - oy, rw, lerp565(topCol, botCol, t));
    }
  }

  // Gradien horizontal mulus
  void fillHGrad(int x, int y, int rw, int rh, uint16_t leftCol, uint16_t rightCol, int step = 2) {
    if (rw <= 0 || rh <= 0 || !hitsY(y, y + rh - 1)) return;
    int denom = (rw > 1) ? (rw - 1) : 1;
    for (int dx = 0; dx < rw; dx += step) {
      int segW = min(step, rw - dx);
      uint8_t t = (uint8_t)((dx * 255) / denom);
      sp->fillRect(x + dx, y - oy, segW, rh, lerp565(leftCol, rightCol, t));
    }
  }

  // Garis glow berlapis
  void drawGlowHLine(int x, int y, int len, uint16_t c, uint16_t bg) {
    if (!hitsY(y - 1, y + 1)) return;
    uint16_t halo = lerp565(bg, c, 90);
    drawHLine(x, y - 1, len, halo);
    drawHLine(x, y + 1, len, halo);
    drawHLine(x, y,     len, c);
  }
  void drawGlowVLine(int x, int y, int len, uint16_t c, uint16_t bg) {
    if (!hitsY(y, y + len)) return;
    uint16_t halo = lerp565(bg, c, 90);
    drawVLine(x - 1, y, len, halo);
    drawVLine(x + 1, y, len, halo);
    drawVLine(x,     y, len, c);
  }

  // Frame Sci-Fi / ROG dengan sudut terpotong (chamfer) & bracket
  void drawChamferFrame(int x, int y, int fw, int fh, int cut, uint16_t edgeCol, uint16_t bracketCol) {
    if (!hitsY(y - 1, y + fh + 1)) return;
    int x2 = x + fw - 1;
    int y2 = y + fh - 1;
    // Garis tipis seluruh bingkai chamfer
    drawHLine(x + cut, y,  fw - cut * 2, edgeCol);
    drawHLine(x + cut, y2, fw - cut * 2, edgeCol);
    drawVLine(x,  y + cut, fh - cut * 2, edgeCol);
    drawVLine(x2, y + cut, fh - cut * 2, edgeCol);
    drawLine(x,        y + cut,  x + cut,  y,  edgeCol);
    drawLine(x2 - cut, y,        x2,       y + cut, edgeCol);
    drawLine(x,        y2 - cut, x + cut,  y2, edgeCol);
    drawLine(x2 - cut, y2,       x2,       y2 - cut, edgeCol);

    // Bracket sudut tebal terang
    int bl = min(14, min(fw, fh) / 4);
    drawHLine(x + cut, y,  bl, bracketCol);
    drawHLine(x + cut, y + 1, bl - 3, bracketCol);
    drawVLine(x, y + cut, bl, bracketCol);
    drawHLine(x2 - cut - bl + 1, y2, bl, bracketCol);
    drawHLine(x2 - cut - bl + 4, y2 - 1, bl - 3, bracketCol);
    drawVLine(x2, y2 - cut - bl + 1, bl, bracketCol);
    drawLine(x,        y + cut,  x + cut,  y,  bracketCol);
    drawLine(x2 - cut, y2,       x2,       y2 - cut, bracketCol);
  }

  // Tick marks mikro presisi
  void drawMicroTicks(int x, int y, int count, int step, int len, uint16_t c) {
    for (int i = 0; i < count; i++) {
      drawVLine(x + i * step, y, (i % 5 == 0) ? (len + 2) : len, c);
    }
  }

  // Wrapper Teks LovyanGFX
  inline void setFont(const lgfx::IFont* f) { sp->setFont(f); }
  inline void setTextSize(uint8_t s)        { sp->setTextSize(s); }
  inline void setTextDatum(uint8_t d)       { sp->setTextDatum(d); }
  inline void setTextColor(uint16_t fg)     { sp->setTextColor(fg); }
  inline void setTextColor(uint16_t fg, uint16_t bg) { sp->setTextColor(fg, bg); }
  inline int  textWidth(const char* s)      { return sp->textWidth(s); }
  inline int  fontHeight()                  { return sp->fontHeight(); }

  void drawText(const char* txt, int x, int y) {
    int fh = sp->fontHeight() + 8;
    if (!hitsY(y - fh, y + fh)) return;
    sp->drawString(txt, x, y - oy);
  }

  // 7-Segment Vektor Bevel (tajam, tanpa pixel kotak pecah)
  void drawSegDigit(char ch, int x, int y, int dw, int dh, int t, uint16_t colTop, uint16_t colBot, uint16_t ghostCol) {
    // Bitmask: bit0=A,1=B,2=C,3=D,4=E,5=F,6=G
    static const uint8_t MAP[12] = {
      0x3F, // 0
      0x06, // 1
      0x5B, // 2
      0x4F, // 3
      0x66, // 4
      0x6D, // 5
      0x7D, // 6
      0x07, // 7
      0x7F, // 8
      0x6F, // 9
      0x40, // -
      0x00  // blank
    };
    int idx = 11;
    if (ch >= '0' && ch <= '9') idx = ch - '0';
    else if (ch == '-') idx = 10;
    uint8_t m = MAP[idx];

    if (!hitsY(y - 2, y + dh + 2)) return;

    int gap = max(1, t / 3);
    int midY = y + dh / 2;
    int colMid = lerp565(colTop, colBot, 128);
    int colA = lerp565(colTop, colBot, 20);
    int colB = lerp565(colTop, colBot, 75);
    int colC = lerp565(colTop, colBot, 185);
    int colD = lerp565(colTop, colBot, 240);

    // Segmen horizontal (dengan bevel ujung)
    auto hSeg = [&](int sy, bool on, uint16_t c) {
      uint16_t fc = on ? c : ghostCol;
      if (!on && ghostCol == 0) return;
      int sx = x + t + gap;
      int sw = dw - (t + gap) * 2;
      if (sw <= 2) return;
      int half = t / 2;
      fillRect(sx, sy, sw, t, fc);
      // Bevel kiri & kanan
      fillTriangle(sx, sy, sx, sy + t - 1, sx - half, sy + half, fc);
      fillTriangle(sx + sw - 1, sy, sx + sw - 1, sy + t - 1, sx + sw - 1 + half, sy + half, fc);
    };

    // Segmen vertikal (dengan bevel ujung)
    auto vSeg = [&](int sx, int sy, int shSeg, bool on, uint16_t c) {
      uint16_t fc = on ? c : ghostCol;
      if (!on && ghostCol == 0) return;
      int top = sy + gap;
      int hh  = shSeg - gap * 2;
      if (hh <= 2) return;
      int half = t / 2;
      fillRect(sx, top, t, hh, fc);
      fillTriangle(sx, top, sx + t - 1, top, sx + half, top - half, fc);
      fillTriangle(sx, top + hh - 1, sx + t - 1, top + hh - 1, sx + half, top + hh - 1 + half, fc);
    };

    int halfH = dh / 2 - t / 2;
    hSeg(y,             (m & 0x01), colA);                     // A
    vSeg(x + dw - t, y + t / 2, halfH, (m & 0x02), colB);      // B
    vSeg(x + dw - t, midY,      halfH, (m & 0x04), colC);      // C
    hSeg(y + dh - t,    (m & 0x08), colD);                     // D
    vSeg(x,          midY,      halfH, (m & 0x10), colC);      // E
    vSeg(x,          y + t / 2, halfH, (m & 0x20), colB);      // F
    hSeg(midY - t / 2,  (m & 0x40), colMid);                   // G
  }

  void drawSegColon(int x, int y, int dh, int t, bool on, uint16_t c, uint16_t ghostCol) {
    uint16_t fc = on ? c : ghostCol;
    if (!on && ghostCol == 0) return;
    int sz = max(3, t);
    fillRoundRect(x, y + dh / 3 - sz / 2, sz, sz, 1, fc);
    fillRoundRect(x, y + (dh * 2) / 3 - sz / 2, sz, sz, 1, fc);
  }

  // Gambar string digit 7-seg (0-9, ':', '-', ' ')
  int drawSegStr(const char* str, int x, int y, int dw, int dh, int t, int spc, bool colonOn,
                 uint16_t colTop, uint16_t colBot, uint16_t ghostCol) {
    int cx = x;
    for (int i = 0; str[i] != '\0'; i++) {
      char ch = str[i];
      if (ch == ':') {
        drawSegColon(cx, y, dh, t, colonOn, lerp565(colTop, colBot, 128), ghostCol);
        cx += max(4, t) + spc;
      } else if (ch == ' ') {
        cx += dw / 2 + spc;
      } else {
        drawSegDigit(ch, cx, y, dw, dh, t, colTop, colBot, ghostCol);
        cx += dw + spc;
      }
    }
    return cx - x;
  }

  // Ikon baterai mini + petir ngecas
  void drawBatteryMini(int x, int y, int bw, int bh, int pct, bool charging, uint16_t col, uint16_t frameCol) {
    drawRoundRect(x, y, bw, bh, 2, frameCol);
    fillRect(x + bw, y + bh / 4, 2, bh / 2, frameCol);
    int inner = ((bw - 4) * constrain(pct, 0, 100)) / 100;
    if (inner > 0) fillRect(x + 2, y + 2, inner, bh - 4, col);
    if (charging) {
      int mx = x + bw / 2;
      int my = y + bh / 2;
      fillTriangle(mx + 1, y + 1, mx - 3, my + 1, mx, my + 1, 0xFFFF);
      fillTriangle(mx - 1, y + bh - 2, mx + 3, my - 1, mx, my - 1, 0xFFFF);
    }
  }

  // Sparkline riwayat voltase
  void drawSparkline(int x, int y, int gw, int gh, const ThemePalette& p) {
    fillRect(x, y, gw, gh, dim565(p.bg, 200));
    drawRect(x, y, gw, gh, p.dimP);
    drawHLine(x + 1, y + gh / 2, gw - 2, lerp565(p.bg, p.muted, 40));
    if (rt.voltHistCount < 2) {
      setFont(&fonts::Font0);
      setTextSize(1);
      setTextDatum(MC_DATUM);
      setTextColor(p.muted);
      drawText("SAMPLING...", x + gw / 2, y + gh / 2);
      return;
    }
    float mn = 5.0f, mx = 0.0f;
    for (uint8_t i = 0; i < rt.voltHistCount; i++) {
      int idx = (rt.voltHistIdx + VOLT_HIST_LEN - rt.voltHistCount + i) % VOLT_HIST_LEN;
      float v = rt.voltHist[idx];
      if (v < mn) mn = v;
      if (v > mx) mx = v;
    }
    if (mx - mn < 0.08f) { mn -= 0.04f; mx += 0.04f; }
    int prevX = 0, prevY = 0;
    for (uint8_t i = 0; i < rt.voltHistCount; i++) {
      int idx = (rt.voltHistIdx + VOLT_HIST_LEN - rt.voltHistCount + i) % VOLT_HIST_LEN;
      float v = rt.voltHist[idx];
      int px = x + 3 + (i * (gw - 6)) / (rt.voltHistCount - 1);
      int py = y + gh - 4 - (int)(((v - mn) / (mx - mn)) * (gh - 8));
      py = constrain(py, y + 2, y + gh - 3);
      if (i > 0) {
        drawLine(prevX, prevY + 1, px, py + 1, dim565(p.primary, 100));
        drawLine(prevX, prevY, px, py, p.primary);
      }
      prevX = px; prevY = py;
    }
    // Titik terakhir menyala
    fillCircle(prevX, prevY, 2, p.white);
  }
};

// ===================== STATE ANIMASI GLOBAL (UPDATE 1x/FRAME) =====================
struct FxStar   { int16_t x; int16_t y; uint8_t spd; uint8_t z; };
struct FxMatCol { int16_t head; uint8_t spd; uint8_t len; uint8_t seed; };

#define FX_STAR_COUNT 26
#define FX_MAT_MAX    30
#define FX_EQ_MAX     16

static FxStar   fxStars[FX_STAR_COUNT];
static FxMatCol fxMat[FX_MAT_MAX];
static uint8_t  fxEqLvl[FX_EQ_MAX];
static uint8_t  fxEqPeak[FX_EQ_MAX];
static uint32_t fxLastUpdateMs = 0;
static bool     fxInited = false;
static float    fxGridOff = 0.0f;
static uint16_t fxTick = 0;

inline void fxInit() {
  randomSeed((uint32_t)esp_random());
  for (int i = 0; i < FX_STAR_COUNT; i++) {
    fxStars[i].x = (int16_t)random(-120, 121);
    fxStars[i].y = (int16_t)random(-120, 121);
    fxStars[i].spd = (uint8_t)random(1, 5);
    fxStars[i].z = (uint8_t)random(1, 4);
  }
  for (int i = 0; i < FX_MAT_MAX; i++) {
    fxMat[i].head = (int16_t)random(-240, 240);
    fxMat[i].spd  = (uint8_t)random(2, 7);
    fxMat[i].len  = (uint8_t)random(4, 14);
    fxMat[i].seed = (uint8_t)random(0, 255);
  }
  for (int i = 0; i < FX_EQ_MAX; i++) {
    fxEqLvl[i] = 20;
    fxEqPeak[i] = 30;
  }
  fxInited = true;
}

inline void fxUpdate(uint32_t nowMs) {
  if (!fxInited) fxInit();
  uint32_t dt = nowMs - fxLastUpdateMs;
  if (dt < 30) return;
  fxLastUpdateMs = nowMs;
  fxTick++;

  // Synthwave grid scroll
  fxGridOff += 0.065f;
  if (fxGridOff >= 1.0f) fxGridOff -= 1.0f;

  // Starfield parallax
  int halfW = scrW / 2 + 12;
  int halfH = scrH / 2 + 12;
  for (int i = 0; i < FX_STAR_COUNT; i++) {
    int dx = fxStars[i].x;
    int dy = fxStars[i].y;
    if (dx == 0 && dy == 0) { dx = 2; dy = 1; }
    fxStars[i].x += (int16_t)((dx * fxStars[i].spd) / 36 + (dx > 0 ? 1 : -1));
    fxStars[i].y += (int16_t)((dy * fxStars[i].spd) / 36 + (dy > 0 ? 1 : -1));
    if (abs(fxStars[i].x) > halfW || abs(fxStars[i].y) > halfH) {
      fxStars[i].x = (int16_t)random(-24, 25);
      fxStars[i].y = (int16_t)random(-24, 25);
      fxStars[i].spd = (uint8_t)random(1, 5);
    }
  }

  // Matrix rain
  int cols = min(FX_MAT_MAX, scrW / 8 + 1);
  for (int i = 0; i < cols; i++) {
    fxMat[i].head += fxMat[i].spd;
    if (fxMat[i].head - fxMat[i].len * 8 > scrH + 8) {
      fxMat[i].head = (int16_t)random(-60, 0);
      fxMat[i].spd  = (uint8_t)random(2, 6);
      fxMat[i].len  = (uint8_t)random(4, 13);
      fxMat[i].seed = (uint8_t)random(0, 255);
    }
  }

  // Equalizer spectrum
  float t = nowMs * 0.0055f;
  for (int i = 0; i < FX_EQ_MAX; i++) {
    float wave = 0.50f
      + 0.28f * sinf(t * (1.1f + (i % 4) * 0.27f) + i * 0.72f)
      + 0.22f * cosf(t * (0.7f + (i % 3) * 0.45f) - i * 0.41f);
    // Bass bump di sisi kiri-tengah
    float boost = (i < 5) ? 1.15f : ((i > 12) ? 0.75f : 0.95f);
    int target = constrain((int)(wave * boost * 98.0f) + random(-6, 7), 8, 100);
    fxEqLvl[i] = (uint8_t)((fxEqLvl[i] * 3 + target * 5) / 8);
    if (fxEqLvl[i] >= fxEqPeak[i]) {
      fxEqPeak[i] = fxEqLvl[i];
    } else if (fxEqPeak[i] > 2) {
      fxEqPeak[i] -= 2;
    }
  }
}

// ===================== BACKGROUND DINAMIS =====================
inline void drawBackground(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  (void)nowMs;
  s.fillScreen(p.bg);

  if (cfg.bgStyle == BG_BLACK) return;

  if (cfg.bgStyle == BG_GRID) {
    int hz = isLand ? (h * 58 / 100) : (h * 62 / 100);
    // Langit glow tipis di dekat horizon
    s.fillVGrad(0, max(0, hz - 22), w, 22, p.bg, lerp565(p.bg, p.secondary, 68));
    // Garis horizon glow
    s.drawGlowHLine(0, hz, w, p.secondary, p.bg);
    // Garis horizontal perspektif bergerak
    for (int i = 0; i < 8; i++) {
      float f = (i + fxGridOff) / 8.0f;
      int gy = hz + (int)(f * f * (h - hz));
      if (gy > hz && gy < h) {
        uint16_t gc = lerp565(p.bg, p.primary, (uint8_t)(40 + f * 90));
        s.drawHLine(0, gy, w, gc);
      }
    }
    // Garis vertikal perspektif menyebar dari tengah horizon
    int cx = w / 2;
    int spread = isLand ? 38 : 26;
    for (int k = -5; k <= 5; k++) {
      int bx = cx + k * spread;
      s.drawLine(cx + k * 5, hz + 1, bx, h - 1, dim565(p.primary, 95));
    }
  } else if (cfg.bgStyle == BG_MATRIX) {
    static const char GLYPHS[] = "0179AFXZ#*$%";
    int cols = min(FX_MAT_MAX, w / 8 + 1);
    s.setFont(&fonts::Font0);
    s.setTextSize(1);
    s.setTextDatum(TL_DATUM);
    for (int i = 0; i < cols; i++) {
      int x = i * 8 + 1;
      for (int k = 0; k < fxMat[i].len; k++) {
        int cy = fxMat[i].head - k * 8;
        if (cy < -8 || cy >= h || !s.hitsY(cy, cy + 8)) continue;
        uint16_t c;
        if (k == 0)      c = p.white;
        else if (k == 1) c = p.primary;
        else             c = lerp565(p.bg, p.primary, (uint8_t)max(18, 165 - k * 14));
        char ch[2];
        ch[0] = GLYPHS[(fxMat[i].seed + k * 7 + (fxTick / 3)) % 12];
        ch[1] = '\0';
        s.setTextColor(c);
        s.drawText(ch, x, cy);
      }
    }
  } else if (cfg.bgStyle == BG_STARFIELD) {
    int cx = w / 2;
    int cy = h / 2;
    for (int i = 0; i < FX_STAR_COUNT; i++) {
      int sx = cx + fxStars[i].x;
      int sy = cy + fxStars[i].y;
      if (sx < 0 || sx >= w || sy < 0 || sy >= h || !s.hitsY(sy - 1, sy + 1)) continue;
      uint16_t sc = (fxStars[i].spd >= 4) ? p.white : ((i & 1) ? p.primary : p.secondary);
      if (fxStars[i].z >= 3) {
        s.fillRect(sx, sy, 2, 2, sc);
      } else {
        s.drawPixel(sx, sy, sc);
      }
    }
  }
}

// ===================== OVERLAY UMUM (AP BADGE, POPUP, HOLD, TRANSISI) =====================
inline void drawWifiBadge(StripSurface& s, int w, int h, const ThemePalette& p) {
  (void)h;
  if (!rt.wifiOn) return;
  int bw = 42, bh = 13;
  int bx = w - bw - 3;
  int by = 3;
  if (!s.hitsY(by, by + bh)) return;
  uint16_t fill = rgb888to565(0x0B3D66);
  s.fillRoundRect(bx, by, bw, bh, 3, fill);
  s.drawRoundRect(bx, by, bw, bh, 3, p.primary);
  s.setFont(&fonts::Font0);
  s.setTextSize(1);
  s.setTextDatum(MC_DATUM);
  s.setTextColor(p.white);
  s.drawText("AP ON", bx + bw / 2, by + bh / 2);
}

inline void drawPopupOverlay(StripSurface& s, int w, int h, const ThemePalette& p) {
  if (!rt.popupActive) return;
  int pw = w - 16;
  int ph = isLand ? 58 : 74;
  int px = 8;
  int py = (h - ph) / 2;
  if (!s.hitsY(py - 2, py + ph + 2)) return;
  s.fillRect(px, py, pw, ph, rgb888to565(0x060B14));
  s.drawChamferFrame(px, py, pw, ph, 7, p.secondary, p.primary);
  s.setFont(&fonts::Font0);
  s.setTextSize(1);
  s.setTextDatum(TC_DATUM);
  s.setTextColor(p.secondary);
  s.drawText("NOTICE", w / 2, py + 7);
  s.setFont(&fonts::Font2);
  s.setTextSize(1);
  s.setTextDatum(MC_DATUM);
  s.setTextColor(p.white);
  s.drawText(rt.popupMsg, w / 2, py + ph / 2 + 6);
}

inline void drawHoldOverlay(StripSurface& s, int w, int h, const ThemePalette& p) {
  if (rt.holdFeedback == 0) return;
  int bh = 38;
  int by = (h - bh) / 2;
  if (!s.hitsY(by - 2, by + bh + 2)) return;
  uint16_t accent = (rt.holdFeedback == 2) ? p.warnCol : p.primary;
  s.fillRect(8, by, w - 16, bh, 0x0000);
  s.drawChamferFrame(8, by, w - 16, bh, 5, accent, p.white);
  s.setFont(&fonts::Font2);
  s.setTextSize(1);
  s.setTextDatum(MC_DATUM);
  s.setTextColor(accent);
  s.drawText(rt.holdFeedback == 2 ? "RESET WIFI!" : "SLEEP...", w / 2, by + 13);
  s.setFont(&fonts::Font0);
  s.setTextColor(p.muted);
  s.drawText("(lepas tombol)", w / 2, by + 29);
}

inline void drawTransitionFX(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  if (!rt.transActive) return;
  uint32_t el = nowMs - rt.transStartMs;
  const uint32_t DUR = 260;
  if (el >= DUR) {
    rt.transActive = false;
    return;
  }
  float prog = (float)el / (float)DUR;
  int scanY = (int)(prog * h);
  // Scanline wipe bar + glitch horizontal slices
  s.fillVGrad(0, max(0, scanY - 6), w, 12, p.bg, p.primary);
  s.drawHLine(0, scanY, w, p.white);
  int g1 = ((el * 7) % max(1, h - 6));
  int g2 = ((el * 13 + 31) % max(1, h - 4));
  s.fillRect((el * 9) % (w / 2), g1, w / 3, 2, p.secondary);
  s.fillRect(0, g2, w / 4, 2, p.primary);
}

// ===================== KONTROL BACKLIGHT, INVERT, ROTASI & LIFECYCLE =====================
inline void displaySetBrightness(uint8_t pct) {
  pct = constrain(pct, 0, 100);
  if (pct == 0) {
    analogWrite(BLK_PIN, 0);
    return;
  }
  // Kurva gamma lembut supaya redup beneran enak dilihat
  int duty = 6 + ((int)pct * (int)pct * 249) / 10000;
  analogWrite(BLK_PIN, constrain(duty, 1, 255));
}

inline void displaySetInvert() {
  tft.invertDisplay(cfg.invertDisplay != 0);
}

inline void displayApplyRotation() {
  tft.setRotation(cfg.rotation & 0x03);
  scrW   = tft.width();
  scrH   = tft.height();
  isLand = (scrW >= scrH);
  stripH = isLand ? 27 : 40; // 240x27*2=12.96KB (5 strip) | 135x40*2=10.8KB (6 strip)

  strip.deleteSprite();
  strip.setColorDepth(16);
  strip.createSprite(scrW, stripH);
}

inline void displayInit() {
  pinMode(BLK_PIN, OUTPUT);
  analogWrite(BLK_PIN, 0);
  tft.init();
  displaySetInvert();
  displayApplyRotation();
  fxInit();
}

// Animasi Boot Sweep cyberpunk
inline void displayBootFX() {
  ThemePalette p = buildPalette(millis());
  displaySetBrightness(cfg.brightness);
  tft.fillScreen(p.bg);
  int cx = scrW / 2;
  int cy = scrH / 2;

  for (int i = 0; i <= 10; i++) {
    int lw = (scrW - 24) * i / 10;
    tft.drawFastHLine(cx - lw / 2, cy - 18, lw, p.primary);
    tft.drawFastHLine(cx - lw / 2, cy + 18, lw, p.secondary);
    delay(22);
  }
  tft.setFont(&fonts::Font4);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(p.white);
  tft.drawString("C3-HUD", cx, cy - 1);
  tft.setFont(&fonts::Font0);
  tft.setTextColor(p.primary);
  tft.drawString("SYSTEM READY", cx, cy + 29);

  int barW = scrW - 56;
  int bx = (scrW - barW) / 2;
  tft.drawRect(bx, cy + 40, barW, 6, p.dimP);
  for (int i = 0; i <= 20; i++) {
    int fw = ((barW - 2) * i) / 20;
    tft.fillRect(bx + 1, cy + 41, fw, 4, lerp565(p.secondary, p.primary, (uint8_t)(i * 12)));
    delay(16);
  }
  delay(120);
}

// Animasi CRT Collapse saat masuk Deep Sleep
inline void displaySleepFX() {
  ThemePalette p = buildPalette(millis());
  int cy = scrH / 2;
  int cx = scrW / 2;
  for (int i = 0; i < 8; i++) {
    int hBand = max(2, (scrH * (8 - i)) / 8);
    tft.fillScreen(0x0000);
    tft.fillRect(0, cy - hBand / 2, scrW, hBand, (i < 5) ? p.dimP : p.primary);
    tft.drawFastHLine(0, cy, scrW, 0xFFFF);
    delay(24);
  }
  for (int i = 0; i < 7; i++) {
    int wBand = (scrW * (7 - i)) / 7;
    tft.fillScreen(0x0000);
    tft.drawFastHLine(cx - wBand / 2, cy, wBand, 0xFFFF);
    delay(20);
  }
  tft.fillScreen(0x0000);
  delay(30);
}

// Loop render per strip 16-bit tanpa tearing
typedef void (*ModeDrawFn)(StripSurface&, int, int, const ThemePalette&, uint32_t);

inline void renderFrame(ModeDrawFn drawFn, uint32_t nowMs, bool allowBg = true) {
  fxUpdate(nowMs);
  ThemePalette p = buildPalette(nowMs);

  for (int y0 = 0; y0 < scrH; y0 += stripH) {
    int curH = min(stripH, scrH - y0);
    StripSurface s(&strip, y0, scrW, curH);
    if (allowBg) drawBackground(s, scrW, scrH, p, nowMs);
    else         s.fillScreen(0x0000);

    drawFn(s, scrW, scrH, p, nowMs);

    drawWifiBadge(s, scrW, scrH, p);
    if (cfg.transFx) drawTransitionFX(s, scrW, scrH, p, nowMs);
    drawPopupOverlay(s, scrW, scrH, p);
    drawHoldOverlay(s, scrW, scrH, p);

    strip.pushSprite(0, y0);
  }
}
