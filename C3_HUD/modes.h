#pragma once

#include "display_fx.h"

// ===================== HELPER WAKTU & TIMER =====================
inline void getLocalTm(struct tm& out) {
  time_t raw = time(nullptr);
  if (raw < 100000) raw = 0;
  time_t adj = raw + (time_t)cfg.tzOffsetHours * 3600L;
  gmtime_r(&adj, &out);
}

inline void formatHM(char* buf, size_t sz, const struct tm& t, bool& isPm) {
  int h = t.tm_hour;
  isPm = (h >= 12);
  if (!cfg.clock24h) {
    h = h % 12;
    if (h == 0) h = 12;
  }
  snprintf(buf, sz, "%02d:%02d", h, t.tm_min);
}

inline const char* dayNameID(int wday) {
  static const char* D[7] = { "MIN", "SEN", "SEL", "RAB", "KAM", "JUM", "SAB" };
  return (wday >= 0 && wday < 7) ? D[wday] : "---";
}

inline const char* monNameID(int mon) {
  static const char* M[12] = { "JAN","FEB","MAR","APR","MEI","JUN","JUL","AGU","SEP","OKT","NOV","DES" };
  return (mon >= 0 && mon < 12) ? M[mon] : "---";
}

inline uint32_t getTimerDisplayMs(uint32_t nowMs) {
  uint32_t el = rt.timerElapsedMs + (rt.timerRunning ? (nowMs - rt.timerStartMs) : 0);
  if (!rt.timerIsCountdown) return el;
  if (el >= rt.timerTargetMs) return 0;
  return rt.timerTargetMs - el;
}

// ===================== MODE 0: JAM KEREN (4 STYLE, DUAL LAYOUT) =====================
inline void drawClockDigital(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  struct tm t; getLocalTm(t);
  bool isPm = false;
  char hm[8], secBuf[6], dateBuf[24];
  formatHM(hm, sizeof(hm), t, isPm);
  snprintf(secBuf, sizeof(secBuf), "%02d", t.tm_sec);
  bool colonOn = ((nowMs / 500UL) & 1) || !cfg.showSeconds;

  uint16_t ghost = lerp565(p.bg, p.clockCol, 22);
  uint16_t cTop  = cfg.rainbowMode ? p.primary : p.clockCol;
  uint16_t cBot  = p.primary;

  if (isLand) {
    s.drawChamferFrame(4, 4, w - 8, h - 8, 8, p.dimP, p.primary);
    // Header hari + tanggal + mini bat
    s.setFont(&fonts::Font0); s.setTextSize(1); s.setTextDatum(TL_DATUM);
    if (cfg.showDay || cfg.showDate) {
      if (rt.clockValid) {
        if (cfg.showDay && cfg.showDate)
          snprintf(dateBuf, sizeof(dateBuf), "%s %02d %s %04d", dayNameID(t.tm_wday), t.tm_mday, monNameID(t.tm_mon), t.tm_year + 1900);
        else if (cfg.showDay)
          snprintf(dateBuf, sizeof(dateBuf), "%s", dayNameID(t.tm_wday));
        else
          snprintf(dateBuf, sizeof(dateBuf), "%02d %s %04d", t.tm_mday, monNameID(t.tm_mon), t.tm_year + 1900);
      } else {
        snprintf(dateBuf, sizeof(dateBuf), "SYNC VIA WEB");
      }
      s.setTextColor(p.textCol);
      s.drawText(dateBuf, 16, 12);
    }
    if (!rt.wifiOn) {
      char bp[8]; snprintf(bp, sizeof(bp), "%d%%", rt.batPct);
      s.drawBatteryMini(w - 38, 11, 22, 10, rt.batPct, rt.isCharging, p.batCol, p.muted);
      s.setTextDatum(TR_DATUM); s.setTextColor(p.batCol);
      s.drawText(bp, w - 42, 12);
    }

    // Angka HH:MM 7-seg vektor besar
    int dw = 32, dh = 62, th = 7, spc = 6;
    int totalW = 4 * (dw + spc) + max(4, th) + spc - spc;
    int sx = (cfg.showSeconds ? 20 : (w - totalW) / 2);
    int sy = 36;
    // Glow tipis di belakang
    s.drawSegStr(hm, sx + 1, sy + 1, dw, dh, th, spc, colonOn, p.dimP, p.dimS, 0);
    s.drawSegStr(hm, sx, sy, dw, dh, th, spc, colonOn, cTop, cBot, ghost);

    // Detik & AM/PM di samping kanan
    if (cfg.showSeconds) {
      s.drawSegStr(secBuf, sx + totalW + 10, sy + 32, 14, 28, 3, 3, false, p.secondary, p.primary, ghost);
    }
    if (!cfg.clock24h) {
      s.setFont(&fonts::Font0); s.setTextDatum(TL_DATUM); s.setTextColor(p.secondary);
      s.drawText(isPm ? "PM" : "AM", sx + totalW + 12, sy + 12);
    }

    // Progress bar detik di bawah
    s.drawHLine(16, h - 22, w - 32, p.dimP);
    if (cfg.showSeconds) {
      int pw = ((w - 32) * t.tm_sec) / 59;
      s.fillHGrad(16, h - 20, pw, 4, p.secondary, p.primary);
    }
    s.drawMicroTicks(16, h - 14, 21, 10, 2, p.dimP);
  } else {
    // PORTRAIT 135x240: HH dan MM ditumpuk gede-gede
    s.drawChamferFrame(4, 4, w - 8, h - 8, 8, p.dimP, p.primary);
    if (!rt.wifiOn) {
      s.drawBatteryMini(14, 12, 22, 10, rt.batPct, rt.isCharging, p.batCol, p.muted);
      char bp[8]; snprintf(bp, sizeof(bp), "%d%%", rt.batPct);
      s.setFont(&fonts::Font0); s.setTextDatum(TL_DATUM); s.setTextColor(p.batCol);
      s.drawText(bp, 42, 13);
    }
    char hh[4], mm[4];
    int hr = t.tm_hour;
    if (!cfg.clock24h) { hr %= 12; if (hr == 0) hr = 12; }
    snprintf(hh, sizeof(hh), "%02d", hr);
    snprintf(mm, sizeof(mm), "%02d", t.tm_min);

    int dw = 40, dh = 64, th = 7, spc = 10;
    int sx = (w - (dw * 2 + spc)) / 2;
    s.drawSegStr(hh, sx, 38, dw, dh, th, spc, false, cTop, cBot, ghost);
    // Separator glow
    s.drawGlowHLine(24, 111, w - 48, colonOn ? p.secondary : p.dimS, p.bg);
    s.drawSegStr(mm, sx, 121, dw, dh, th, spc, false, cTop, p.secondary, ghost);

    if (cfg.showSeconds) {
      int pw = ((w - 28) * t.tm_sec) / 59;
      s.fillRect(14, 194, w - 28, 3, p.dimP);
      s.fillHGrad(14, 194, pw, 3, p.secondary, p.primary);
      s.setFont(&fonts::Font0); s.setTextDatum(MC_DATUM); s.setTextColor(p.primary);
      s.drawText(secBuf, w / 2, 206);
    }
    if (cfg.showDay || cfg.showDate) {
      if (rt.clockValid)
        snprintf(dateBuf, sizeof(dateBuf), "%s %02d %s", dayNameID(t.tm_wday), t.tm_mday, monNameID(t.tm_mon));
      else
        snprintf(dateBuf, sizeof(dateBuf), "SYNC VIA WEB");
      s.setFont(&fonts::Font0); s.setTextDatum(BC_DATUM); s.setTextColor(p.textCol);
      s.drawText(dateBuf, w / 2, h - 12);
    }
  }
}

inline void drawClockSplit(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  struct tm t; getLocalTm(t);
  bool isPm = false;
  char hm[8], secBuf[6], dateBuf[20], bp[8], vb[10];
  formatHM(hm, sizeof(hm), t, isPm);
  snprintf(secBuf, sizeof(secBuf), "%02d", t.tm_sec);
  snprintf(bp, sizeof(bp), "%d%%", rt.batPct);
  snprintf(vb, sizeof(vb), "%.2fV", rt.batVolt);
  bool colonOn = ((nowMs / 500UL) & 1) || !cfg.showSeconds;
  uint16_t ghost = lerp565(p.bg, p.clockCol, 20);

  if (isLand) {
    int divX = 160;
    s.drawChamferFrame(3, 3, w - 6, h - 6, 7, p.dimP, p.primary);
    s.drawGlowVLine(divX, 12, h - 24, p.primary, p.bg);

    // Kiri: jam + tanggal + detik
    s.setFont(&fonts::Font0); s.setTextDatum(TL_DATUM); s.setTextColor(p.secondary);
    if (rt.clockValid)
      snprintf(dateBuf, sizeof(dateBuf), "%s %02d %s", dayNameID(t.tm_wday), t.tm_mday, monNameID(t.tm_mon));
    else
      snprintf(dateBuf, sizeof(dateBuf), "UNSYNCED");
    if (cfg.showDate || cfg.showDay) s.drawText(dateBuf, 14, 14);

    s.drawSegStr(hm, 14, 38, 25, 50, 5, 5, colonOn, p.clockCol, p.primary, ghost);
    if (cfg.showSeconds) {
      s.setFont(&fonts::Font2); s.setTextDatum(TL_DATUM); s.setTextColor(p.secondary);
      s.drawText(secBuf, 14, 100);
    }
    if (!cfg.clock24h) {
      s.setFont(&fonts::Font0); s.setTextDatum(TR_DATUM); s.setTextColor(p.muted);
      s.drawText(isPm ? "PM" : "AM", divX - 10, 14);
    }
    // Sparkline kecil di bawah kiri
    s.drawSparkline(42, 98, divX - 52, 24, p);

    // Kanan: % baterai + bar vertikal
    s.setFont(&fonts::Font4); s.setTextDatum(MC_DATUM); s.setTextColor(p.batCol);
    s.drawText(bp, divX + 38, 30);
    int barX = divX + 20, barY = 50, barW = 36, barH = 58;
    s.drawRoundRect(barX, barY, barW, barH, 4, p.muted);
    s.fillRect(barX + 10, barY - 4, barW - 20, 4, p.muted);
    int fillH = ((barH - 6) * rt.batPct) / 100;
    if (fillH > 0) s.fillVGrad(barX + 3, barY + barH - 3 - fillH, barW - 6, fillH, p.primary, p.batCol);

    s.setFont(&fonts::Font0); s.setTextDatum(BC_DATUM); s.setTextColor(p.textCol);
    s.drawText(vb, divX + 38, h - 11);
  } else {
    // Portrait: atas jam, tengah glow divider, bawah baterai & sparkline
    int divY = 114;
    s.drawChamferFrame(3, 3, w - 6, h - 6, 7, p.dimP, p.primary);
    s.drawGlowHLine(12, divY, w - 24, p.primary, p.bg);

    s.setFont(&fonts::Font0); s.setTextDatum(TC_DATUM); s.setTextColor(p.secondary);
    if (rt.clockValid)
      snprintf(dateBuf, sizeof(dateBuf), "%s %02d %s", dayNameID(t.tm_wday), t.tm_mday, monNameID(t.tm_mon));
    else
      snprintf(dateBuf, sizeof(dateBuf), "SYNC WEB");
    s.drawText(dateBuf, w / 2, 18);

    s.drawSegStr(hm, 14, 40, 21, 46, 5, 4, colonOn, p.clockCol, p.primary, ghost);
    if (cfg.showSeconds) {
      s.setFont(&fonts::Font0); s.setTextDatum(MC_DATUM); s.setTextColor(p.secondary);
      s.drawText(secBuf, w / 2, 99);
    }

    s.setFont(&fonts::Font4); s.setTextDatum(MC_DATUM); s.setTextColor(p.batCol);
    s.drawText(bp, w / 2, 138);
    s.drawRoundRect(16, 158, w - 36, 16, 3, p.muted);
    s.fillRect(w - 20, 162, 4, 8, p.muted);
    int fw = ((w - 42) * rt.batPct) / 100;
    if (fw > 0) s.fillHGrad(19, 161, fw, 10, p.secondary, p.batCol);
    s.setFont(&fonts::Font0); s.setTextDatum(MC_DATUM); s.setTextColor(p.textCol);
    s.drawText(vb, w / 2, 184);
    s.drawSparkline(14, 195, w - 28, 32, p);
  }
}

inline void drawClockAnalog(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  (void)nowMs;
  struct tm t; getLocalTm(t);
  int cx = isLand ? 78 : (w / 2);
  int cy = isLand ? (h / 2) : 84;
  int r  = isLand ? 56 : 54;

  // Ring luar & dalam dial mecha
  s.drawCircle(cx, cy, r, p.primary);
  s.drawCircle(cx, cy, r - 3, p.dimP);
  s.drawCircle(cx, cy, r / 3, p.dimS);

  // 60 tick marks
  for (int i = 0; i < 60; i++) {
    float ang = (i * 6 - 90) * 0.01745329f;
    float cs = cosf(ang), sn = sinf(ang);
    int len = (i % 5 == 0) ? 7 : 3;
    int rOut = r - 4;
    int rIn  = rOut - len;
    uint16_t tc = (i % 15 == 0) ? p.white : ((i % 5 == 0) ? p.primary : p.dimP);
    s.drawLine(cx + (int)(cs * rIn), cy + (int)(sn * rIn), cx + (int)(cs * rOut), cy + (int)(sn * rOut), tc);
  }

  // Jarum jam & menit (blade triangle)
  auto hand = [&](float deg, int len, int thick, uint16_t c) {
    float a  = (deg - 90.0f) * 0.01745329f;
    float ax = cosf(a), ay = sinf(a);
    float px = -ay * thick, py = ax * thick;
    s.fillTriangle(cx + (int)(ax * len), cy + (int)(ay * len),
                   cx + (int)px, cy + (int)py,
                   cx - (int)px, cy - (int)py, c);
  };
  float hDeg = ((t.tm_hour % 12) + t.tm_min / 60.0f) * 30.0f;
  float mDeg = (t.tm_min + t.tm_sec / 60.0f) * 6.0f;
  hand(hDeg, r - 24, 4, p.clockCol);
  hand(mDeg, r - 12, 3, p.primary);

  if (cfg.showSeconds) {
    float sAng = (t.tm_sec * 6 - 90) * 0.01745329f;
    s.drawLine(cx - (int)(cosf(sAng) * 10), cy - (int)(sinf(sAng) * 10),
               cx + (int)(cosf(sAng) * (r - 9)), cy + (int)(sinf(sAng) * (r - 9)), p.secondary);
  }
  s.fillCircle(cx, cy, 4, p.white);
  s.fillCircle(cx, cy, 2, p.secondary);

  char hm[8], dateBuf[20], bp[8];
  bool isPm = false;
  formatHM(hm, sizeof(hm), t, isPm);
  snprintf(dateBuf, sizeof(dateBuf), "%s %02d %s", dayNameID(t.tm_wday), t.tm_mday, monNameID(t.tm_mon));
  snprintf(bp, sizeof(bp), "%d%%", rt.batPct);

  if (isLand) {
    int rx = 186;
    s.drawChamferFrame(142, 16, w - 148, h - 32, 6, p.dimP, p.primary);
    s.setFont(&fonts::Font2); s.setTextDatum(MC_DATUM); s.setTextColor(p.clockCol);
    s.drawText(hm, rx, 40);
    s.setFont(&fonts::Font0); s.setTextColor(p.textCol);
    if (cfg.showDate || cfg.showDay) s.drawText(rt.clockValid ? dateBuf : "SYNC WEB", rx, 62);
    s.setTextColor(p.batCol); s.setFont(&fonts::Font2);
    s.drawText(bp, rx, 86);
    s.drawBatteryMini(rx - 14, 98, 28, 11, rt.batPct, rt.isCharging, p.batCol, p.muted);
  } else {
    s.drawChamferFrame(10, 152, w - 20, 74, 6, p.dimP, p.primary);
    s.setFont(&fonts::Font4); s.setTextDatum(MC_DATUM); s.setTextColor(p.clockCol);
    s.drawText(hm, w / 2, 174);
    s.setFont(&fonts::Font0); s.setTextColor(p.textCol);
    if (cfg.showDate || cfg.showDay) s.drawText(rt.clockValid ? dateBuf : "SYNC WEB", w / 2, 198);
    s.setTextColor(p.batCol);
    char bLine[18]; snprintf(bLine, sizeof(bLine), "BAT %d%%  %.2fV", rt.batPct, rt.batVolt);
    s.drawText(bLine, w / 2, 213);
  }
}

inline void drawClockNight(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  (void)p;
  struct tm t; getLocalTm(t);
  bool isPm = false;
  char hm[8], info[24];
  formatHM(hm, sizeof(hm), t, isPm);
  uint16_t nightCol = rgb888to565(0x881A10); // Merah/amber redup adem di mata
  uint16_t nightDim = rgb888to565(0x420C06);
  bool colonOn = ((nowMs / 1000UL) & 1) == 0;

  if (isLand) {
    int dw = 36, dh = 66, th = 7, spc = 7;
    int tw = 4 * (dw + spc) + max(4, th);
    s.drawSegStr(hm, (w - tw) / 2, 26, dw, dh, th, spc, colonOn, nightCol, nightDim, 0);
    snprintf(info, sizeof(info), "%s %02d %s  |  %d%%", dayNameID(t.tm_wday), t.tm_mday, monNameID(t.tm_mon), rt.batPct);
    s.setFont(&fonts::Font0); s.setTextDatum(BC_DATUM); s.setTextColor(nightCol);
    s.drawText(info, w / 2, h - 12);
  } else {
    char hh[4], mm[4];
    int hr = t.tm_hour;
    if (!cfg.clock24h) { hr %= 12; if (hr == 0) hr = 12; }
    snprintf(hh, sizeof(hh), "%02d", hr);
    snprintf(mm, sizeof(mm), "%02d", t.tm_min);
    int dw = 40, dh = 68, th = 7, spc = 10;
    int sx = (w - (dw * 2 + spc)) / 2;
    s.drawSegStr(hh, sx, 34, dw, dh, th, spc, false, nightCol, nightDim, 0);
    s.drawSegStr(mm, sx, 118, dw, dh, th, spc, false, nightCol, nightDim, 0);
    snprintf(info, sizeof(info), "%d%%  %.2fV", rt.batPct, rt.batVolt);
    s.setFont(&fonts::Font0); s.setTextDatum(BC_DATUM); s.setTextColor(nightCol);
    s.drawText(info, w / 2, h - 16);
  }
}

inline void drawModeClock(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  switch (cfg.clockStyle) {
    case CLK_SPLIT:  drawClockSplit(s, w, h, p, nowMs);  break;
    case CLK_ANALOG: drawClockAnalog(s, w, h, p, nowMs); break;
    case CLK_NIGHT:  drawClockNight(s, w, h, p, nowMs);  break;
    default:         drawClockDigital(s, w, h, p, nowMs); break;
  }
}

// ===================== MODE 1: HUD PERSENTASE BATERAI (DUAL LAYOUT) =====================
inline void drawModeBatt(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  char pctBuf[8], vBuf[14], adcBuf[18];
  snprintf(pctBuf, sizeof(pctBuf), "%d", rt.batPct);
  snprintf(vBuf, sizeof(vBuf), "%.2f V", rt.batVolt);
  snprintf(adcBuf, sizeof(adcBuf), "ADC %.0f mV", rt.batAdcMv);

  const char* stTxt = rt.isCharging ? "CHARGING" : "DISCHARGING";
  uint16_t stCol = rt.isCharging ? rgb888to565(0x00F08A) : p.secondary;
  int shimmer = (int)((nowMs / 45UL) % 10);

  // Gambar bar sel miring cyberpunk
  auto drawSlantedBar = [&](int bx, int by, int bw, int bh, int cells) {
    int gap = 3;
    int cw = (bw - (cells - 1) * gap) / cells;
    int activeCells = (rt.batPct * cells + 99) / 100;
    if (rt.batPct == 0) activeCells = 0;
    for (int i = 0; i < cells; i++) {
      int cx = bx + i * (cw + gap);
      bool on = (i < activeCells);
      uint16_t cc;
      if (!on) {
        cc = lerp565(p.bg, p.muted, 35);
      } else {
        uint8_t grad = (uint8_t)((i * 255) / max(1, cells - 1));
        cc = lerp565(rgb888to565(0xFF2E43), p.batCol, grad);
        if (rt.isCharging && ((i % 10) == shimmer)) cc = p.white;
      }
      int slant = 4;
      s.fillTriangle(cx + slant, by, cx + cw + slant, by, cx, by + bh, cc);
      s.fillTriangle(cx + cw + slant, by, cx + cw, by + bh, cx, by + bh, cc);
    }
  };

  if (isLand) {
    s.drawChamferFrame(4, 4, w - 8, h - 8, 8, p.dimP, p.batCol);

    // Pill status kiri atas
    int pw = rt.isCharging ? 66 : 82;
    s.fillRoundRect(14, 12, pw, 15, 3, dim565(stCol, 70));
    s.drawRoundRect(14, 12, pw, 15, 3, stCol);
    s.setFont(&fonts::Font0); s.setTextDatum(MC_DATUM); s.setTextColor(stCol);
    s.drawText(stTxt, 14 + pw / 2, 19);

    // Angka besar 7-seg %
    int len = strlen(pctBuf);
    int dw = 28, dh = 46, th = 6, spc = 5;
    s.drawSegStr(pctBuf, 16, 36, dw, dh, th, spc, false, p.white, p.batCol, lerp565(p.bg, p.batCol, 18));
    s.setFont(&fonts::Font4); s.setTextDatum(TL_DATUM); s.setTextColor(p.batCol);
    s.drawText("%", 18 + len * (dw + spc), 42);

    // Bar sel miring di tengah bawah
    drawSlantedBar(14, 90, w - 34, 16, 12);

    // Panel kanan atas: Voltage + Sparkline
    int gx = 138;
    s.setFont(&fonts::Font2); s.setTextDatum(TR_DATUM); s.setTextColor(p.primary);
    if (!rt.wifiOn) s.drawText(vBuf, w - 14, 12);
    else            s.drawText(vBuf, w - 14, 22);
    s.drawSparkline(gx, 40, w - gx - 14, 40, p);

    // Footer info
    s.setFont(&fonts::Font0); s.setTextDatum(TL_DATUM); s.setTextColor(p.textCol);
    if (cfg.showAdcMv) s.drawText(adcBuf, 16, h - 18);
    s.setTextDatum(TR_DATUM); s.setTextColor(p.muted);
    char lim[24]; snprintf(lim, sizeof(lim), "%.1f-%.1fV", cfg.vMin, cfg.vMax);
    s.drawText(lim, w - 14, h - 18);
  } else {
    s.drawChamferFrame(4, 4, w - 8, h - 8, 8, p.dimP, p.batCol);
    int pw = rt.isCharging ? 72 : 88;
    s.fillRoundRect((w - pw) / 2, 20, pw, 15, 3, dim565(stCol, 70));
    s.drawRoundRect((w - pw) / 2, 20, pw, 15, 3, stCol);
    s.setFont(&fonts::Font0); s.setTextDatum(MC_DATUM); s.setTextColor(stCol);
    s.drawText(stTxt, w / 2, 27);

    int len = strlen(pctBuf);
    int dw = 28, dh = 52, th = 6, spc = 5;
    int tw = len * (dw + spc) + 18;
    int sx = (w - tw) / 2;
    s.drawSegStr(pctBuf, sx, 50, dw, dh, th, spc, false, p.white, p.batCol, lerp565(p.bg, p.batCol, 18));
    s.setFont(&fonts::Font4); s.setTextDatum(TL_DATUM); s.setTextColor(p.batCol);
    s.drawText("%", sx + len * (dw + spc) + 2, 54);

    drawSlantedBar(12, 114, w - 28, 18, 9);

    s.setFont(&fonts::Font4); s.setTextDatum(MC_DATUM); s.setTextColor(p.primary);
    s.drawText(vBuf, w / 2, 150);

    s.drawSparkline(12, 168, w - 24, 44, p);

    if (cfg.showAdcMv) {
      s.setFont(&fonts::Font0); s.setTextDatum(BC_DATUM); s.setTextColor(p.muted);
      s.drawText(adcBuf, w / 2, h - 11);
    }
  }
}

// ===================== MODE 2: LAYAR STATUS VIDEO (KOSONG / UPLOAD) =====================
inline void drawVideoStatusScreen(StripSurface& s, int w, int h, const ThemePalette& p, const char* l1, const char* l2) {
  s.drawChamferFrame(6, 6, w - 12, h - 12, 8, p.dimP, p.secondary);
  int cy = h / 2;
  s.setFont(&fonts::Font2); s.setTextDatum(MC_DATUM); s.setTextColor(p.primary);
  s.drawText(l1, w / 2, cy - 12);
  s.setFont(&fonts::Font0); s.setTextColor(p.textCol);
  s.drawText(l2, w / 2, cy + 10);
  s.setTextColor(p.muted);
  s.drawText("2x klik -> Web AP", w / 2, cy + 28);
}

// ===================== MODE 3: CUSTOM TEKS & RUNNING TEXT =====================
inline void drawModeText(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  s.drawChamferFrame(4, 4, w - 8, h - 8, 8, p.dimP, p.primary);

  const char* mainTxt = (strlen(cfg.textMain) > 0) ? cfg.textMain : "C3-HUD";
  const char* subTxt  = cfg.textSub;
  const lgfx::IFont* fnt = (cfg.textSize >= 3) ? (const lgfx::IFont*)&fonts::Font4
                         : (cfg.textSize == 2) ? (const lgfx::IFont*)&fonts::Font2
                         :                       (const lgfx::IFont*)&fonts::Font0;
  int cy = isLand ? (strlen(subTxt) ? 54 : h / 2) : (strlen(subTxt) ? 102 : h / 2);

  s.setFont(fnt);
  s.setTextSize(1);
  int tw = s.textWidth(mainTxt);

  if (cfg.textStyle == TXT_SCROLL) {
    int total = w + tw + 30;
    int pxPerSec = 18 + cfg.scrollSpeed * 14;
    int off = (int)((nowMs * (uint32_t)pxPerSec / 1000UL) % (uint32_t)max(1, total));
    int tx = w - off;
    s.setTextDatum(ML_DATUM);
    s.setTextColor(p.dimP); s.drawText(mainTxt, tx + 1, cy + 1);
    s.setTextColor(p.textCol); s.drawText(mainTxt, tx, cy);
  } else if (cfg.textStyle == TXT_TYPEWRITER) {
    int len = strlen(mainTxt);
    uint32_t stepMs = (uint32_t)max(55, 220 - cfg.scrollSpeed * 16);
    int showN = (int)((nowMs / stepMs) % (uint32_t)(len + 8));
    if (showN > len) showN = len;
    char buf[52];
    strncpy(buf, mainTxt, showN);
    buf[showN] = '\0';
    if ((nowMs / 280UL) & 1) { buf[showN] = '_'; buf[showN + 1] = '\0'; }
    s.setTextDatum(MC_DATUM);
    s.setTextColor(p.textCol);
    s.drawText(buf, w / 2, cy);
  } else if (cfg.textStyle == TXT_GLITCH) {
    bool hit = ((nowMs / 120UL) % 7 == 0);
    int dx = hit ? (int)((nowMs % 7) - 3) : 0;
    int dy = hit ? (int)((nowMs % 3) - 1) : 0;
    s.setTextDatum(MC_DATUM);
    if (hit) {
      s.setTextColor(rgb888to565(0xFF0044)); s.drawText(mainTxt, w / 2 - 3 + dx, cy + dy);
      s.setTextColor(rgb888to565(0x00FFEE)); s.drawText(mainTxt, w / 2 + 3 - dx, cy - dy);
      s.fillRect(10, cy + ((nowMs * 5) % 16) - 8, w - 20, 2, p.secondary);
    }
    s.setTextColor(p.white);
    s.drawText(mainTxt, w / 2, cy);
  } else if (cfg.textStyle == TXT_RAINBOW) {
    int len = strlen(mainTxt);
    int sx = (w - tw) / 2;
    s.setTextDatum(ML_DATUM);
    char ch[2] = { 0, 0 };
    int cx = sx;
    for (int i = 0; i < len; i++) {
      ch[0] = mainTxt[i];
      uint16_t cc = hsvTo565((uint16_t)((nowMs / 6UL + i * 24) % 360), 235, 255);
      s.setTextColor(cc);
      s.drawText(ch, cx, cy);
      cx += s.textWidth(ch);
    }
  } else {
    // TXT_STATIC
    s.setTextDatum(MC_DATUM);
    s.setTextColor(p.dimP); s.drawText(mainTxt, w / 2 + 1, cy + 1);
    s.setTextColor(p.textCol); s.drawText(mainTxt, w / 2, cy);
  }

  // Sub-teks + garis pemisah glow
  if (strlen(subTxt) > 0) {
    int gy = isLand ? 82 : 132;
    s.drawGlowHLine(24, gy, w - 48, p.secondary, p.bg);
    s.setFont(&fonts::Font0); s.setTextDatum(MC_DATUM); s.setTextColor(p.primary);
    s.drawText(subTxt, w / 2, gy + 16);
  }
  s.drawMicroTicks(16, h - 14, isLand ? 20 : 10, 10, 2, p.dimP);
}

// ===================== MODE 4: ARC REACTOR / MECHA CORE =====================
inline void drawModeReactor(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  int cx = isLand ? 72 : (w / 2);
  int cy = isLand ? (h / 2) : 88;
  float a1 = fmodf(nowMs * 0.085f, 360.0f);
  float a2 = 360.0f - fmodf(nowMs * 0.055f, 360.0f);
  float a3 = fmodf(nowMs * 0.14f, 360.0f);
  float pulse = 0.5f + 0.5f * sinf(nowMs * 0.006f);
  uint16_t coreCol = (rt.batPct <= cfg.lowBatPct) ? p.batCol : p.primary;

  // 4 cincin kontra-rotasi
  s.drawCircle(cx, cy, 54, p.dimP);
  for (int i = 0; i < 4; i++) {
    s.fillArc(cx, cy, 46, 51, a1 + i * 90, a1 + i * 90 + 52, p.primary);
  }
  // 12 segmen koil
  for (int i = 0; i < 12; i++) {
    float deg = a2 + i * 30.0f;
    s.fillArc(cx, cy, 34, 42, deg, deg + 16, (i & 1) ? p.secondary : p.dimP);
  }
  s.fillArc(cx, cy, 24, 29, a3, a3 + 115, p.white);
  s.fillArc(cx, cy, 24, 29, a3 + 180, a3 + 295, coreCol);

  // Breathing core glow
  int cr = 13 + (int)(pulse * 4.0f);
  s.fillCircle(cx, cy, cr + 4, dim565(coreCol, 110));
  s.fillCircle(cx, cy, cr, coreCol);
  s.fillCircle(cx, cy, max(6, cr - 5), p.white);

  char bp[8], vb[12], chg[16];
  snprintf(bp, sizeof(bp), "%d%%", rt.batPct);
  snprintf(vb, sizeof(vb), "%.2f V", rt.batVolt);
  snprintf(chg, sizeof(chg), "%s", rt.isCharging ? "CHARGING" : "NOMINAL");

  if (isLand) {
    s.drawChamferFrame(136, 18, w - 144, h - 36, 7, p.dimP, coreCol);
    s.setFont(&fonts::Font0); s.setTextDatum(TC_DATUM); s.setTextColor(p.secondary);
    s.drawText("ARC CORE", 184, 28);
    s.setFont(&fonts::Font4); s.setTextDatum(MC_DATUM); s.setTextColor(p.batCol);
    s.drawText(bp, 184, 58);
    s.setFont(&fonts::Font2); s.setTextColor(p.textCol);
    s.drawText(vb, 184, 84);
    s.setFont(&fonts::Font0); s.setTextColor(coreCol);
    s.drawText(chg, 184, 102);
  } else {
    s.drawChamferFrame(12, 158, w - 24, 68, 7, p.dimP, coreCol);
    s.setFont(&fonts::Font4); s.setTextDatum(MC_DATUM); s.setTextColor(p.batCol);
    s.drawText(bp, w / 2, 180);
    s.setFont(&fonts::Font2); s.setTextColor(p.textCol);
    s.drawText(vb, w / 2, 202);
    s.setFont(&fonts::Font0); s.setTextColor(coreCol);
    s.drawText(chg, w / 2, 217);
  }
}

// ===================== MODE 5: CYBER EQUALIZER + JAM & BATERAI =====================
inline void drawModeEq(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  (void)nowMs;
  struct tm t; getLocalTm(t);
  bool isPm = false;
  char hm[8], bp[8];
  formatHM(hm, sizeof(hm), t, isPm);
  snprintf(bp, sizeof(bp), "%d%%", rt.batPct);

  s.drawChamferFrame(4, 4, w - 8, h - 8, 6, p.dimP, p.primary);

  // Header jam kecil & baterai %
  s.setFont(&fonts::Font0); s.setTextDatum(TL_DATUM); s.setTextColor(p.clockCol);
  s.drawText(rt.clockValid ? hm : "SPECTRUM", 12, 12);
  if (!rt.wifiOn) {
    s.setTextDatum(TR_DATUM); s.setTextColor(p.batCol);
    s.drawText(bp, w - 12, 12);
  }

  int bars = isLand ? 16 : 11;
  int padX = 12;
  int gap  = 3;
  int bw   = (w - padX * 2 - (bars - 1) * gap) / bars;
  int baseLine = isLand ? 96 : 172;
  int maxBarH  = isLand ? 64 : 122;
  int reflH    = isLand ? 22 : 38;

  // Baseline glow
  s.drawGlowHLine(padX, baseLine + 1, w - padX * 2, p.dimP, p.bg);

  for (int i = 0; i < bars; i++) {
    int bx = padX + i * (bw + gap);
    int bh = (fxEqLvl[i] * maxBarH) / 100;
    int pk = (fxEqPeak[i] * maxBarH) / 100;
    uint16_t topC = cfg.rainbowMode ? hsvTo565((p.baseHue + i * 20) % 360, 240, 255) : p.secondary;
    uint16_t botC = cfg.rainbowMode ? hsvTo565((p.baseHue + i * 20 + 60) % 360, 240, 220) : p.primary;

    // Bar segmen tajam
    for (int y = 0; y < bh; y += 4) {
      int segH = min(3, bh - y);
      uint8_t grad = (uint8_t)((y * 255) / max(1, maxBarH));
      s.fillRect(bx, baseLine - y - segH, bw, segH, lerp565(botC, topC, grad));
    }
    // Peak hold cap jatuh pelan
    s.fillRect(bx, baseLine - pk - 2, bw, 2, p.white);

    // Pantulan cermin tipis di bawah baseline
    int rh = min(reflH, bh / 3);
    if (rh > 0) s.fillVGrad(bx, baseLine + 3, bw, rh, dim565(botC, 95), p.bg);
  }
  if (!isLand) {
    s.setFont(&fonts::Font0); s.setTextDatum(BC_DATUM); s.setTextColor(p.muted);
    char bLine[20]; snprintf(bLine, sizeof(bLine), "BAT %d%%  %.2fV", rt.batPct, rt.batVolt);
    s.drawText(bLine, w / 2, h - 12);
  }
}

// ===================== MODE 6: BADGE / NICKNAME PLATE + LASER BORDER =====================
inline void drawModeBadge(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  int px = 6, py = 6, pw = w - 12, ph = h - 12;
  s.drawRect(px, py, pw, ph, p.dimP);

  // Laser border bergerak mengelilingi perimeter kartu
  int perim = (pw + ph) * 2;
  int segLen = 58;
  int head = (int)((nowMs / 10UL) % (uint32_t)perim);
  auto drawLaserAt = [&](int dist, uint16_t c) {
    dist %= perim;
    if (dist < 0) dist += perim;
    int lx = px, ly = py;
    if (dist < pw) { lx = px + dist; ly = py; }
    else if (dist < pw + ph) { lx = px + pw - 1; ly = py + (dist - pw); }
    else if (dist < pw * 2 + ph) { lx = px + pw - 1 - (dist - pw - ph); ly = py + ph - 1; }
    else { lx = px; ly = py + ph - 1 - (dist - pw * 2 - ph); }
    s.fillRect(lx - 1, ly - 1, 3, 3, c);
  };
  for (int i = 0; i < segLen; i += 3) {
    uint8_t t = (uint8_t)((i * 255) / segLen);
    drawLaserAt(head - i, lerp565(p.white, p.primary, t));
    drawLaserAt(head + perim / 2 - i, lerp565(p.white, p.secondary, t));
  }

  const char* nick  = strlen(cfg.badgeNick)  ? cfg.badgeNick  : "PLAYER";
  const char* motto = strlen(cfg.badgeMotto) ? cfg.badgeMotto : "C3-HUD UNIT";
  const char* tag   = strlen(cfg.badgeTag)   ? cfg.badgeTag   : "ACTIVE";

  int tagW = max(56, (int)strlen(tag) * 7 + 16);
  int tagY = isLand ? 16 : 28;
  s.fillRoundRect((w - tagW) / 2, tagY, tagW, 15, 3, dim565(p.secondary, 95));
  s.drawRoundRect((w - tagW) / 2, tagY, tagW, 15, 3, p.secondary);
  s.setFont(&fonts::Font0); s.setTextDatum(MC_DATUM); s.setTextColor(p.white);
  s.drawText(tag, w / 2, tagY + 7);

  // Nickname besar dengan bayangan glow
  int ny = isLand ? 60 : 106;
  s.setFont(isLand ? (const lgfx::IFont*)&fonts::Font4 : (const lgfx::IFont*)&fonts::Font2);
  s.setTextDatum(MC_DATUM);
  s.setTextColor(p.dimP); s.drawText(nick, w / 2 + 1, ny + 1);
  s.setTextColor(p.white); s.drawText(nick, w / 2, ny);

  int gy = isLand ? 84 : 132;
  s.drawGlowHLine(24, gy, w - 48, p.primary, p.bg);

  s.setFont(&fonts::Font0); s.setTextDatum(MC_DATUM); s.setTextColor(p.textCol);
  s.drawText(motto, w / 2, gy + 16);

  // Battery mini footer
  char foot[22]; snprintf(foot, sizeof(foot), "PWR %d%%  |  %.2fV", rt.batPct, rt.batVolt);
  s.setTextColor(p.batCol); s.setTextDatum(BC_DATUM);
  s.drawText(foot, w / 2, h - 14);
}

// ===================== MODE 7: MINI STOPWATCH / COUNTDOWN TIMER =====================
inline void drawModeTimer(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  uint32_t dispMs = getTimerDisplayMs(nowMs);
  uint32_t totSec = (dispMs + 500) / 1000;
  uint32_t mins   = totSec / 60;
  uint32_t secs   = totSec % 60;
  char tb[10];
  snprintf(tb, sizeof(tb), "%02lu:%02lu", (unsigned long)min(mins, 99UL), (unsigned long)secs);

  bool alert = rt.timerIsCountdown && (dispMs <= 10000UL) && ((nowMs / 250UL) & 1) && (rt.timerRunning || dispMs == 0);
  uint16_t ringCol = alert ? p.warnCol : (rt.timerRunning ? p.primary : p.secondary);

  float prog = 0.0f;
  if (rt.timerIsCountdown && rt.timerTargetMs > 0) {
    prog = (float)dispMs / (float)rt.timerTargetMs;
  } else {
    prog = (float)(dispMs % 60000UL) / 60000.0f;
  }
  prog = constrain(prog, 0.0f, 1.0f);

  int cx = isLand ? 68 : (w / 2);
  int cy = isLand ? (h / 2) : 86;
  int r  = isLand ? 50 : 52;

  s.drawCircle(cx, cy, r, p.dimP);
  if (prog > 0.01f) {
    s.fillArc(cx, cy, r - 8, r - 1, -90.0f, -90.0f + prog * 360.0f, ringCol);
  }
  s.setFont(&fonts::Font2); s.setTextDatum(MC_DATUM); s.setTextColor(alert ? p.warnCol : p.white);
  s.drawText(tb, cx, cy);

  const char* mLbl = rt.timerIsCountdown ? "COUNTDOWN" : "STOPWATCH";
  const char* sLbl = rt.timerRunning ? "RUNNING" : (rt.timerIsCountdown && dispMs == 0 ? "SELESAI!" : "PAUSED");

  if (isLand) {
    s.drawChamferFrame(130, 18, w - 138, h - 36, 7, p.dimP, ringCol);
    s.setFont(&fonts::Font0); s.setTextDatum(MC_DATUM); s.setTextColor(p.secondary);
    s.drawText(mLbl, 182, 38);
    s.setFont(&fonts::Font2); s.setTextColor(ringCol);
    s.drawText(sLbl, 182, 62);
    s.setFont(&fonts::Font0); s.setTextColor(p.muted);
    s.drawText("Kontrol di Web", 182, 86);
    char bp[12]; snprintf(bp, sizeof(bp), "BAT %d%%", rt.batPct);
    s.setTextColor(p.batCol);
    s.drawText(bp, 182, 102);
  } else {
    s.drawChamferFrame(12, 154, w - 24, 72, 7, p.dimP, ringCol);
    s.setFont(&fonts::Font0); s.setTextDatum(MC_DATUM); s.setTextColor(p.secondary);
    s.drawText(mLbl, w / 2, 172);
    s.setFont(&fonts::Font2); s.setTextColor(ringCol);
    s.drawText(sLbl, w / 2, 192);
    s.setFont(&fonts::Font0); s.setTextColor(p.batCol);
    char bp[16]; snprintf(bp, sizeof(bp), "BAT %d%%  %.2fV", rt.batPct, rt.batVolt);
    s.drawText(bp, w / 2, 212);
  }
}

// ===================== DISPATCHER MODE NON-VIDEO =====================
inline void drawActiveMode(StripSurface& s, int w, int h, const ThemePalette& p, uint32_t nowMs) {
  switch (cfg.activeMode) {
    case MODE_CLOCK:   drawModeClock(s, w, h, p, nowMs);   break;
    case MODE_BATT:    drawModeBatt(s, w, h, p, nowMs);    break;
    case MODE_VIDEO:
      drawVideoStatusScreen(s, w, h, p,
        rt.uploading ? "UPLOADING..." : "NO VIDEO",
        rt.uploading ? "Video dijeda" : "Upload .mjpeg via Web");
      break;
    case MODE_TEXT:    drawModeText(s, w, h, p, nowMs);    break;
    case MODE_REACTOR: drawModeReactor(s, w, h, p, nowMs); break;
    case MODE_EQ:      drawModeEq(s, w, h, p, nowMs);      break;
    case MODE_BADGE:   drawModeBadge(s, w, h, p, nowMs);   break;
    case MODE_TIMER:   drawModeTimer(s, w, h, p, nowMs);   break;
    default:           drawModeClock(s, w, h, p, nowMs);   break;
  }
}
