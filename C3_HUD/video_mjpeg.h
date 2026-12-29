#pragma once

#include <LittleFS.h>
#include <JPEGDEC.h>
#include <strings.h>
#include "modes.h"

#define VID_MAX_FILES         16
#define VID_BUF_PRIMARY_SIZE  24576U   // 24 KB (lega untuk 240x135 baseline q=5..12)
#define VID_BUF_FALLBACK_SIZE 16384U   // 16 KB cadangan jika heap sedang ketat

struct VideoEntry {
  char   name[40];
  size_t size;
};

// ===================== STATE PEMUTAR VIDEO =====================
static JPEGDEC    vidJpeg;
static File       vidFile;
static uint8_t*   vidBuf           = nullptr;
static size_t     vidBufCap        = 0;

static VideoEntry vidList[VID_MAX_FILES];
static uint8_t    vidCount         = 0;
static int        vidListIdx       = 0;
static bool       vidFsReady       = false;

static uint32_t   vidLastDrawMs    = 0;
static uint32_t   vidFpsWinStart   = 0;
static uint16_t   vidFpsCounter    = 0;
static uint8_t    vidConsecErr     = 0;

static bool       vidNeedBgClear   = true;
static int        vidLastDstW      = 0;
static int        vidLastDstH      = 0;
static int        vidLastScaleDiv  = 1;
static bool       vidLastWifiOn    = false;
static uint8_t    vidLastOverlay   = 0;
static bool       vidLastPopup     = false;
static uint8_t    vidLastHold      = 0;
static uint32_t   vidLastFallback  = 0;

// Offset aktif untuk callback JPEGDEC
static int        vidCurOx         = 0;
static int        vidCurOy         = 0;

// ===================== HELPER NAMA & EKSTENSI =====================
inline bool vidIsMjpegExt(const char* name) {
  if (!name) return false;
  size_t len = strlen(name);
  if (len >= 6 && strcasecmp(name + len - 6, ".mjpeg") == 0) return true;
  if (len >= 5 && strcasecmp(name + len - 5, ".mjpg")  == 0) return true;
  return false;
}

inline void vidNormalizePath(const char* raw, char* out, size_t outSz) {
  if (!out || outSz == 0) return;
  if (!raw || raw[0] == '\0') { out[0] = '\0'; return; }
  if (raw[0] == '/') safeStrCopy(out, outSz, raw);
  else snprintf(out, outSz, "/%s", raw);
}

// ===================== BUFFER & FILE HANDLE =====================
inline bool videoAllocBuf() {
  if (vidBuf) return true;
  size_t freeH = ESP.getFreeHeap();
  size_t want  = (freeH > 65000U) ? VID_BUF_PRIMARY_SIZE : VID_BUF_FALLBACK_SIZE;
  if (freeH < want + 18000U) return false;
  vidBuf = (uint8_t*)malloc(want);
  if (!vidBuf && want > VID_BUF_FALLBACK_SIZE) {
    want = VID_BUF_FALLBACK_SIZE;
    vidBuf = (uint8_t*)malloc(want);
  }
  vidBufCap = vidBuf ? want : 0;
  return (vidBuf != nullptr);
}

inline void videoFreeBuf() {
  if (vidBuf) {
    free(vidBuf);
    vidBuf = nullptr;
    vidBufCap = 0;
  }
}

inline void videoCloseFile() {
  if (vidFile) vidFile.close();
}

inline void videoStop() {
  videoCloseFile();
  videoFreeBuf();
  rt.videoFpsActual = 0;
  vidFpsCounter = 0;
  vidNeedBgClear = true;
}

inline void videoResetView() {
  vidNeedBgClear  = true;
  vidLastDstW     = 0;
  vidLastDstH     = 0;
  vidLastScaleDiv = 1;
  vidConsecErr    = 0;
  rt.videoErr     = false;
}

inline void videoOnRotationChanged() {
  videoResetView();
}

// ===================== MOUNT & SCAN LITTLEFS =====================
inline bool videoMountFS() {
  if (vidFsReady) return true;
  if (!LittleFS.begin(true)) {
    vidFsReady = false;
    return false;
  }
  vidFsReady = true;
  return true;
}

inline void videoScanFiles() {
  vidCount = 0;
  if (!videoMountFS()) {
    rt.videoCount = 0;
    return;
  }
  File root = LittleFS.open("/");
  if (!root || !root.isDirectory()) {
    rt.videoCount = 0;
    return;
  }
  File f = root.openNextFile();
  while (f && vidCount < VID_MAX_FILES) {
    if (!f.isDirectory()) {
      char norm[40];
      vidNormalizePath(f.name(), norm, sizeof(norm));
      if (vidIsMjpegExt(norm)) {
        safeStrCopy(vidList[vidCount].name, sizeof(vidList[vidCount].name), norm);
        vidList[vidCount].size = f.size();
        vidCount++;
      }
    }
    f = root.openNextFile();
  }
  root.close();

  // Urutkan alfabetis agar urutan playlist rapi
  for (uint8_t i = 0; i + 1 < vidCount; i++) {
    for (uint8_t j = i + 1; j < vidCount; j++) {
      if (strcasecmp(vidList[i].name, vidList[j].name) > 0) {
        VideoEntry tmp = vidList[i];
        vidList[i] = vidList[j];
        vidList[j] = tmp;
      }
    }
  }

  rt.videoCount = vidCount;
  if (vidCount == 0) {
    vidListIdx = 0;
    rt.currentPlaying[0] = '\0';
    return;
  }
  // Sinkronkan index terhadap cfg.videoFile jika masih ada
  int found = -1;
  if (strlen(cfg.videoFile) > 0) {
    for (uint8_t i = 0; i < vidCount; i++) {
      if (strcmp(vidList[i].name, cfg.videoFile) == 0) {
        found = i;
        break;
      }
    }
  }
  if (found >= 0) {
    vidListIdx = found;
  } else {
    vidListIdx = 0;
    safeStrCopy(cfg.videoFile, sizeof(cfg.videoFile), vidList[0].name);
  }
}

inline uint8_t     videoGetFileCount()          { return vidCount; }
inline const char* videoGetFileName(uint8_t i)  { return (i < vidCount) ? vidList[i].name : ""; }
inline size_t      videoGetFileSize(uint8_t i)  { return (i < vidCount) ? vidList[i].size : 0; }

inline void videoSelectFile(const char* name) {
  char norm[40];
  vidNormalizePath(name, norm, sizeof(norm));
  safeStrCopy(cfg.videoFile, sizeof(cfg.videoFile), norm);
  for (uint8_t i = 0; i < vidCount; i++) {
    if (strcmp(vidList[i].name, norm) == 0) {
      vidListIdx = i;
      break;
    }
  }
  videoCloseFile();
  videoResetView();
}

// Dipanggil dari handler upload WebServer
inline void videoPauseForUpload() {
  rt.uploading = true;
  if (cfg.autoPauseUpload) {
    videoStop();
  } else {
    videoCloseFile();
  }
}

inline void videoResumeAfterUpload() {
  rt.uploading = false;
  videoScanFiles();
  videoResetView();
}

// ===================== CALLBACK GAMBAR JPEGDEC =====================
static int videoJpegDrawCB(JPEGDRAW* pDraw) {
  // Pakai RGB565_BIG_ENDIAN + tft.setSwapBytes(true) agar DMA kirim langsung
  tft.pushImage(
    vidCurOx + pDraw->x,
    vidCurOy + pDraw->y,
    pDraw->iWidth,
    pDraw->iHeight,
    (uint16_t*)pDraw->pPixels
  );
  return 1;
}

// ===================== BUKA FILE AKTIF / LANJUT PLAYLIST =====================
inline bool videoOpenCurrent(bool advanceNext) {
  videoCloseFile();
  if (vidCount == 0) return false;

  if (advanceNext && cfg.videoMode == 1 && vidCount > 1) {
    vidListIdx = (vidListIdx + 1) % vidCount;
    safeStrCopy(cfg.videoFile, sizeof(cfg.videoFile), vidList[vidListIdx].name);
  } else if (cfg.videoMode == 0) {
    // Mode Loop 1: pastikan index menunjuk cfg.videoFile
    bool ok = false;
    for (uint8_t i = 0; i < vidCount; i++) {
      if (strcmp(vidList[i].name, cfg.videoFile) == 0) {
        vidListIdx = i;
        ok = true;
        break;
      }
    }
    if (!ok) {
      vidListIdx = 0;
      safeStrCopy(cfg.videoFile, sizeof(cfg.videoFile), vidList[0].name);
    }
  }

  const char* path = vidList[vidListIdx].name;
  vidFile = LittleFS.open(path, "r");
  if (!vidFile || vidFile.isDirectory()) {
    videoCloseFile();
    return false;
  }
  safeStrCopy(rt.currentPlaying, sizeof(rt.currentPlaying), path);
  return true;
}

// ===================== BACA 1 FRAME MJPEG (SOI 0xFFD8 .. EOI 0xFFD9) =====================
// Return: >0 panjang frame, -1 EOF, -2 bukan MJPEG valid, -3 frame melebihi buffer
inline int videoReadNextFrame() {
  if (!vidFile || !vidBuf || vidBufCap < 1024) return -2;

  uint8_t chunk[256];
  int prev = -1;
  uint32_t scanned = 0;

  while (true) {
    int n = vidFile.read(chunk, sizeof(chunk));
    if (n <= 0) return -1;

    for (int i = 0; i < n; i++) {
      uint8_t b = chunk[i];
      if (prev == 0xFF && b == 0xD8) {
        // Awal frame JPEG ditemukan
        vidBuf[0] = 0xFF;
        vidBuf[1] = 0xD8;
        size_t outLen = 2;
        bool overflow = false;
        uint8_t prevByte = 0xD8;

        // Proses sisa byte di chunk saat ini
        for (int j = i + 1; j < n; j++) {
          uint8_t tb = chunk[j];
          if (!overflow) {
            if (outLen < vidBufCap) vidBuf[outLen++] = tb;
            else overflow = true;
          }
          if (prevByte == 0xFF && tb == 0xD9) {
            size_t leftover = (size_t)(n - 1 - j);
            if (leftover > 0) {
              vidFile.seek(vidFile.position() - leftover, SeekSet);
            }
            return overflow ? -3 : (int)outLen;
          }
          prevByte = tb;
        }

        // Lanjut baca langsung ke vidBuf sampai bertemu EOI (0xFF 0xD9)
        while (true) {
          size_t space = overflow ? sizeof(chunk) : (vidBufCap - outLen);
          if (space == 0) {
            overflow = true;
            space = sizeof(chunk);
          }
          size_t req = min(space, (size_t)(overflow ? sizeof(chunk) : 512U));
          uint8_t* dst = overflow ? chunk : (vidBuf + outLen);
          int nr = vidFile.read(dst, req);
          if (nr <= 0) return -1;

          for (int j = 0; j < nr; j++) {
            uint8_t tb = dst[j];
            if (prevByte == 0xFF && tb == 0xD9) {
              size_t finalLen = overflow ? 0 : (outLen + (size_t)j + 1);
              size_t leftover = (size_t)(nr - 1 - j);
              if (leftover > 0) {
                vidFile.seek(vidFile.position() - leftover, SeekSet);
              }
              return overflow ? -3 : (int)finalLen;
            }
            prevByte = tb;
          }
          if (!overflow) outLen += (size_t)nr;
        }
      }
      prev = b;
      scanned++;
      if (scanned > 65536UL) return -2;
    }
  }
}

// ===================== DEKORASI MARGIN CENTER-FIT =====================
inline void videoDrawMargins(int ox, int oy, int dw, int dh, int scaleDiv, const ThemePalette& p) {
  tft.fillScreen(p.bg);
  if (dw >= scrW && dh >= scrH) return;

  int fx = max(0, ox - 1);
  int fy = max(0, oy - 1);
  int fw = min(scrW - fx, dw + 2);
  int fh = min(scrH - fy, dh + 2);
  tft.drawRect(fx, fy, fw, fh, p.dimP);

  int bl = 10;
  if (ox >= 4) {
    int lh = min(bl, dh);
    tft.drawFastVLine(ox - 3, oy, lh, p.primary);
    tft.drawFastVLine(ox - 3, oy + dh - lh, lh, p.secondary);
    tft.drawFastVLine(ox + dw + 2, oy, lh, p.primary);
    tft.drawFastVLine(ox + dw + 2, oy + dh - lh, lh, p.secondary);
  }
  if (oy >= 4) {
    int lw = min(bl, dw);
    tft.drawFastHLine(ox, oy - 3, lw, p.primary);
    tft.drawFastHLine(ox + dw - lw, oy - 3, lw, p.secondary);
    tft.drawFastHLine(ox, oy + dh + 2, lw, p.primary);
    tft.drawFastHLine(ox + dw - lw, oy + dh + 2, lw, p.secondary);
  }

  tft.setFont(&fonts::Font0);
  tft.setTextSize(1);
  tft.setTextColor(p.muted);
  if (scaleDiv > 1 && oy >= 14) {
    char lbl[18];
    snprintf(lbl, sizeof(lbl), "FIT 1/%d", scaleDiv);
    tft.setTextDatum(BC_DATUM);
    tft.drawString(lbl, scrW / 2, oy - 5);
  } else if (scaleDiv > 1 && ox >= 22) {
    char lbl[8];
    tft.setTextDatum(MC_DATUM);
    tft.drawString("FIT", ox / 2, scrH / 2 - 6);
    snprintf(lbl, sizeof(lbl), "1/%d", scaleDiv);
    tft.drawString(lbl, ox / 2, scrH / 2 + 6);
  }
}

// ===================== OVERLAY LANGSUNG DI ATAS VIDEO =====================
inline void videoDrawDirectOverlays(const ThemePalette& p, uint32_t nowMs) {
  // Overlay % Baterai (pojok kiri atas)
  if (cfg.videoOverlay & 1) {
    char bBuf[10];
    snprintf(bBuf, sizeof(bBuf), "%d%%", rt.batPct);
    int bw = (rt.batPct >= 100) ? 46 : 40;
    int bx = 3, by = 3, bh = 14;
    tft.fillRoundRect(bx, by, bw, bh, 3, rgb888to565(0x060B14));
    tft.drawRoundRect(bx, by, bw, bh, 3, p.batCol);
    tft.fillCircle(bx + 7, by + 7, 3, p.batCol);
    if (rt.isCharging) {
      tft.drawPixel(bx + 7, by + 7, p.white);
    }
    tft.setFont(&fonts::Font0);
    tft.setTextSize(1);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(p.white);
    tft.drawString(bBuf, bx + 13, by + 7);
  }

  // Overlay Jam Mini (pojok kanan bawah)
  if (cfg.videoOverlay & 2) {
    struct tm t; getLocalTm(t);
    bool isPm = false;
    char hm[10];
    if (rt.clockValid) formatHM(hm, sizeof(hm), t, isPm);
    else snprintf(hm, sizeof(hm), "--:--");
    int cw = 38, ch = 14;
    int cx = scrW - cw - 3;
    int cy = scrH - ch - 3;
    tft.fillRoundRect(cx, cy, cw, ch, 3, rgb888to565(0x060B14));
    tft.drawRoundRect(cx, cy, cw, ch, 3, p.dimP);
    tft.setFont(&fonts::Font0);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(p.clockCol);
    tft.drawString(hm, cx + cw / 2, cy + ch / 2);
  }

  // Badge AP ON (pojok kanan atas)
  if (rt.wifiOn) {
    int bw = 42, bh = 13;
    int bx = scrW - bw - 3;
    int by = 3;
    tft.fillRoundRect(bx, by, bw, bh, 3, rgb888to565(0x0B3D66));
    tft.drawRoundRect(bx, by, bw, bh, 3, p.primary);
    tft.setFont(&fonts::Font0);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(p.white);
    tft.drawString("AP ON", bx + bw / 2, by + bh / 2);
  }

  // Efek garis transisi ringan saat baru masuk MODE_VIDEO
  if (cfg.transFx && rt.transActive) {
    uint32_t el = nowMs - rt.transStartMs;
    if (el >= 260) {
      rt.transActive = false;
    } else {
      int sy = (int)((el * (uint32_t)scrH) / 260UL);
      tft.drawFastHLine(0, sy, scrW, p.white);
      if (sy > 0) tft.drawFastHLine(0, sy - 1, scrW, p.primary);
    }
  }

  // Popup notifikasi kilat
  if (rt.popupActive) {
    int pw = scrW - 16;
    int ph = isLand ? 58 : 74;
    int px = 8, py = (scrH - ph) / 2;
    tft.fillRect(px, py, pw, ph, rgb888to565(0x060B14));
    tft.drawRect(px, py, pw, ph, p.secondary);
    tft.drawFastHLine(px, py, 16, p.primary);
    tft.drawFastHLine(px + pw - 16, py + ph - 1, 16, p.primary);
    tft.setFont(&fonts::Font0);
    tft.setTextSize(1);
    tft.setTextDatum(TC_DATUM);
    tft.setTextColor(p.secondary);
    tft.drawString("NOTICE", scrW / 2, py + 7);
    tft.setFont(&fonts::Font2);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(p.white);
    tft.drawString(rt.popupMsg, scrW / 2, py + ph / 2 + 6);
  }

  // Indikator Hold Tombol (Sleep / Reset Wi-Fi)
  if (rt.holdFeedback != 0) {
    int bh = 38, by = (scrH - bh) / 2;
    uint16_t ac = (rt.holdFeedback == 2) ? p.warnCol : p.primary;
    tft.fillRect(8, by, scrW - 16, bh, 0x0000);
    tft.drawRect(8, by, scrW - 16, bh, ac);
    tft.setFont(&fonts::Font2);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ac);
    tft.drawString(rt.holdFeedback == 2 ? "RESET WIFI!" : "SLEEP...", scrW / 2, by + 13);
    tft.setFont(&fonts::Font0);
    tft.setTextColor(p.muted);
    tft.drawString("(lepas tombol)", scrW / 2, by + 29);
  }
}

// ===================== FALLBACK LAYAR STATUS (THROTTLED) =====================
inline void videoDrawStatusFallback(uint32_t nowMs, const char* l1, const char* l2) {
  if (nowMs - vidLastFallback < 80) return;
  vidLastFallback = nowMs;
  auto fn = [&](StripSurface& s, int w, int h, const ThemePalette& p, uint32_t) {
    drawVideoStatusScreen(s, w, h, p, l1, l2);
  };
  fxUpdate(nowMs);
  ThemePalette p = buildPalette(nowMs);
  for (int y0 = 0; y0 < scrH; y0 += stripH) {
    int curH = min(stripH, scrH - y0);
    StripSurface s(&strip, y0, scrW, curH);
    drawBackground(s, scrW, scrH, p, nowMs);
    fn(s, scrW, scrH, p, nowMs);
    drawWifiBadge(s, scrW, scrH, p);
    drawPopupOverlay(s, scrW, scrH, p);
    drawHoldOverlay(s, scrW, scrH, p);
    strip.pushSprite(0, y0);
  }
}

// ===================== TICK UTAMA PEMUTAR VIDEO =====================
inline void videoUpdate(uint32_t nowMs) {
  // 1. Auto-pause saat upload berlangsung
  if (rt.uploading && cfg.autoPauseUpload) {
    videoDrawStatusFallback(nowMs, "UPLOADING...", "Video dijeda");
    return;
  }

  // 2. Belum ada file MJPEG di LittleFS
  if (vidCount == 0) {
    videoDrawStatusFallback(nowMs, "NO VIDEO", "Upload .mjpeg via Web");
    return;
  }

  // 3. Jika file rusak berturut-turut, tampilkan status error (tidak hang loop)
  if (rt.videoErr) {
    videoDrawStatusFallback(nowMs, "BAD MJPEG", "Pakai baseline yuvj420p");
    return;
  }

  // 4. Batasi kecepatan ke Target FPS
  uint32_t intervalMs = 1000UL / (uint32_t)constrain(cfg.videoFps, 5, 30);
  if (nowMs - vidLastDrawMs < intervalMs) return;

  // 5. Pastikan buffer & file terbuka
  if (!videoAllocBuf()) {
    videoDrawStatusFallback(nowMs, "LOW RAM", "Matikan Wi-Fi lalu coba");
    return;
  }
  if (!vidFile) {
    if (!videoOpenCurrent(false)) {
      vidConsecErr++;
      if (vidConsecErr >= 3) rt.videoErr = true;
      return;
    }
    vidNeedBgClear = true;
  }

  // 6. Baca 1 frame MJPEG
  int flen = videoReadNextFrame();
  if (flen == -1) {
    // EOF -> Loop 1 atau lanjut file berikutnya di Playlist
    if (!videoOpenCurrent(true)) {
      vidConsecErr++;
      if (vidConsecErr >= 3) rt.videoErr = true;
      return;
    }
    flen = videoReadNextFrame();
    if (flen <= 0) {
      vidConsecErr++;
      if (vidConsecErr >= 5) rt.videoErr = true;
      return;
    }
    vidNeedBgClear = true;
  } else if (flen == -3) {
    // Frame terlalu besar (>24 KB), lewati frame ini saja
    vidLastDrawMs = nowMs;
    return;
  } else if (flen < 0) {
    vidConsecErr++;
    if (cfg.videoMode == 1 && vidCount > 1) videoOpenCurrent(true);
    else vidFile.seek(0, SeekSet);
    if (vidConsecErr >= 5) rt.videoErr = true;
    return;
  }

  // 7. Decode & Render Center-Fit dengan JPEGDEC
  if (!vidJpeg.openRAM(vidBuf, flen, videoJpegDrawCB)) {
    vidConsecErr++;
    if (vidConsecErr >= 5) rt.videoErr = true;
    return;
  }

  int jw = vidJpeg.getWidth();
  int jh = vidJpeg.getHeight();
  int scaleFlag = 0;
  int scaleDiv  = 1;

  if (jw > scrW || jh > scrH) {
    if (jw / 2 <= scrW && jh / 2 <= scrH) {
      scaleFlag = JPEG_SCALE_HALF;    scaleDiv = 2;
    } else if (jw / 4 <= scrW && jh / 4 <= scrH) {
      scaleFlag = JPEG_SCALE_QUARTER; scaleDiv = 4;
    } else {
      scaleFlag = JPEG_SCALE_EIGHTH;  scaleDiv = 8;
    }
  }

  int dstW = max(1, jw / scaleDiv);
  int dstH = max(1, jh / scaleDiv);
  int ox   = (scrW - dstW) / 2;
  int oy   = (scrH - dstH) / 2;

  // Bersihkan margin jika orientasi/ukuran/overlay/popup baru berubah
  if (vidLastWifiOn != rt.wifiOn ||
      vidLastOverlay != cfg.videoOverlay ||
      (vidLastPopup && !rt.popupActive) ||
      (vidLastHold != 0 && rt.holdFeedback == 0) ||
      dstW != vidLastDstW || dstH != vidLastDstH ||
      scaleDiv != vidLastScaleDiv) {
    vidNeedBgClear = true;
  }

  ThemePalette p = buildPalette(nowMs);
  if (vidNeedBgClear) {
    videoDrawMargins(ox, oy, dstW, dstH, scaleDiv, p);
    vidNeedBgClear  = false;
    vidLastDstW     = dstW;
    vidLastDstH     = dstH;
    vidLastScaleDiv = scaleDiv;
  }

  vidCurOx = ox;
  vidCurOy = oy;

  vidJpeg.setPixelType(RGB565_BIG_ENDIAN);
  tft.setSwapBytes(true);
  tft.setClipRect(max(0, ox), max(0, oy), min(scrW, dstW), min(scrH, dstH));
  int ok = vidJpeg.decode(0, 0, scaleFlag);
  tft.clearClipRect();
  tft.setSwapBytes(false);
  vidJpeg.close();

  if (!ok) {
    vidConsecErr++;
    if (vidConsecErr >= 5) rt.videoErr = true;
    return;
  }

  vidConsecErr   = 0;
  vidLastDrawMs  = nowMs;
  vidLastWifiOn  = rt.wifiOn;
  vidLastOverlay = cfg.videoOverlay;
  vidLastPopup   = rt.popupActive;
  vidLastHold    = rt.holdFeedback;

  // 8. Gambar overlay ringan di atas frame
  videoDrawDirectOverlays(p, nowMs);

  // 9. Hitung FPS aktual
  vidFpsCounter++;
  if (nowMs - vidFpsWinStart >= 1000UL) {
    rt.videoFpsActual = vidFpsCounter;
    vidFpsCounter     = 0;
    vidFpsWinStart    = nowMs;
  }
}
