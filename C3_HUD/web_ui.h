#pragma once

#include <Arduino.h>

static const char WEB_INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>C3-HUD Control</title>
<style>
:root{--bg:#070a10;--card:#101622;--bd:#1f2d42;--tx:#e8f2ff;--mut:#7c90ad;--cy:#00e5ff;--pk:#ff2d85;--ok:#00e676;--wn:#ffab00;--rd:#ff4455}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;padding:0 0 28px;background:var(--bg);color:var(--tx);font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;font-size:14px}
.hdr{position:sticky;top:0;z-index:20;background:rgba(7,10,16,.94);backdrop-filter:blur(8px);border-bottom:1px solid var(--bd);padding:10px 12px 0}
.top{display:flex;justify-content:space-between;align-items:center;margin-bottom:8px}
.brand{font-weight:800;font-size:16px;letter-spacing:1.2px;color:var(--cy);display:flex;align-items:center;gap:6px}
.dot{width:8px;height:8px;border-radius:50%;background:var(--ok);box-shadow:0 0 8px var(--ok)}
.dot.off{background:var(--rd);box-shadow:0 0 8px var(--rd)}
.pill{font-size:11px;padding:3px 8px;border-radius:99px;background:#162235;border:1px solid var(--bd);color:var(--mut)}
.tabs{display:flex;gap:6px;overflow-x:auto;padding-bottom:10px;scrollbar-width:none}
.tabs::-webkit-scrollbar{display:none}
.tab{flex:0 0 auto;border:1px solid var(--bd);background:#0c121c;color:var(--mut);padding:7px 12px;border-radius:9px;font-size:12px;font-weight:700;cursor:pointer}
.tab.act{background:linear-gradient(135deg,#004d5c,#1f1030);border-color:var(--cy);color:#fff;box-shadow:0 0 10px rgba(0,229,255,.22)}
.wrap{max-width:520px;margin:0 auto;padding:12px}
.pane{display:none}.pane.act{display:block}
.card{background:var(--card);border:1px solid var(--bd);border-radius:12px;padding:12px;margin-bottom:12px}
.ct{font-size:11px;font-weight:800;letter-spacing:1px;text-transform:uppercase;color:var(--cy);margin-bottom:10px;display:flex;justify-content:space-between;align-items:center}
.grid2{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.grid3{display:grid;grid-template-columns:repeat(3,1fr);gap:7px}
.grid4{display:grid;grid-template-columns:repeat(2,1fr);gap:7px}
.stat{background:#0b1019;border:1px solid #192536;border-radius:10px;padding:9px 10px}
.slbl{font-size:10px;color:var(--mut);text-transform:uppercase;letter-spacing:.6px}
.sval{font-size:19px;font-weight:800;margin-top:2px;color:#fff}
.sval.cy{color:var(--cy)}.sval.ok{color:var(--ok)}.sval.wn{color:var(--wn)}.sval.rd{color:var(--rd)}
.hero{display:flex;align-items:center;justify-content:space-between;gap:10px}
.bpct{font-size:40px;font-weight:900;line-height:1;letter-spacing:-1px}
.bsub{font-size:12px;color:var(--mut);margin-top:4px}
.pbar{height:8px;background:#080c12;border:1px solid var(--bd);border-radius:99px;overflow:hidden;margin-top:8px}
.pfill{height:100%;background:linear-gradient(90deg,var(--cy),var(--ok));width:0%;transition:width .25s}
canvas#spark{width:100%;height:78px;background:#070b12;border:1px solid #1a283b;border-radius:8px;display:block}
label{display:block;font-size:12px;color:var(--mut);margin:8px 0 4px}
input[type=text],input[type=password],input[type=number],input[type=datetime-local],select{width:100%;padding:9px 10px;border-radius:8px;border:1px solid #263850;background:#090e16;color:#fff;font-size:13px;outline:none}
input:focus,select:focus{border-color:var(--cy)}
input[type=range]{width:100%;accent-color:var(--cy)}
input[type=color]{width:100%;height:34px;border:1px solid var(--bd);border-radius:8px;background:#090e16;padding:2px;cursor:pointer}
.btn{width:100%;padding:9px 12px;border-radius:9px;border:1px solid transparent;background:var(--cy);color:#041016;font-weight:800;font-size:12px;cursor:pointer;margin-top:8px}
.btn:active{transform:scale(.98)}
.btn.sec{background:#182436;border-color:#2a3e5a;color:var(--tx)}
.btn.warn{background:#2d2208;border-color:var(--wn);color:var(--wn)}
.btn.dng{background:#2e1016;border-color:var(--rd);color:#ff8a96}
.btn.ok{background:var(--ok);color:#031a0d}
.btn.sm{padding:6px 9px;margin-top:0;width:auto;font-size:11px}
.mbtn{padding:9px 6px;border-radius:9px;border:1px solid #24354d;background:#0c131f;color:var(--tx);font-size:12px;font-weight:700;cursor:pointer;text-align:center}
.mbtn.act{border-color:var(--cy);background:#0d2a36;color:var(--cy);box-shadow:inset 0 0 0 1px rgba(0,229,255,.35)}
.row{display:flex;justify-content:space-between;align-items:center;gap:8px;padding:6px 0;border-bottom:1px solid #162030}
.row:last-child{border-bottom:none}
.row label{margin:0;color:var(--tx);font-size:13px}
.chk{display:flex;align-items:center;gap:7px;font-size:12px;color:var(--tx);background:#0c131f;border:1px solid #1c2a3f;border-radius:8px;padding:7px 8px;cursor:pointer}
.chk input{width:16px;height:16px;accent-color:var(--cy);margin:0}
.sw{width:40px;height:22px;accent-color:var(--cy);cursor:pointer}
.chips{display:flex;flex-wrap:wrap;gap:6px;margin-top:6px}
.chip{padding:5px 9px;font-size:11px;font-weight:700;border-radius:99px;border:1px solid #2a3e5a;background:#0d1624;color:var(--tx);cursor:pointer}
.chip:active{border-color:var(--cy);color:var(--cy)}
.fitem{display:flex;justify-content:space-between;align-items:center;gap:8px;padding:8px 9px;background:#0a1019;border:1px solid #1b2a3e;border-radius:9px;margin-top:7px}
.fitem.act{border-color:var(--cy)}
.fname{font-size:12px;font-weight:700;word-break:break-all}
.fsize{font-size:10px;color:var(--mut)}
.fact{display:flex;gap:5px;flex:0 0 auto}
.tmr{font-size:34px;font-weight:900;text-align:center;letter-spacing:2px;color:var(--cy);padding:8px 0;background:#080c14;border:1px solid #1b293d;border-radius:10px}
.hint{font-size:11px;color:var(--mut);line-height:1.45;margin-top:6px}
.code{font-family:monospace;font-size:10.5px;background:#070a10;border:1px solid #1b283b;border-radius:7px;padding:7px;color:#9edfff;word-break:break-all;margin-top:6px}
#toast{position:fixed;bottom:14px;left:50%;transform:translateX(-50%) translateY(80px);background:#122436;border:1px solid var(--cy);color:#fff;padding:8px 16px;border-radius:99px;font-size:12px;font-weight:700;z-index:99;transition:transform .22s;box-shadow:0 6px 20px rgba(0,0,0,.6);max-width:90%;text-align:center}
#toast.show{transform:translateX(-50%) translateY(0)}
</style>
</head>
<body>
<div class="hdr">
  <div class="top">
    <div class="brand"><span class="dot" id="connDot"></span>C3-HUD</div>
    <span class="pill" id="clkBadge">SYNC --:--</span>
  </div>
  <div class="tabs">
    <button class="tab act" data-t="p1" onclick="showTab('p1')">Dashboard</button>
    <button class="tab" data-t="p2" onclick="showTab('p2')">Tampilan</button>
    <button class="tab" data-t="p3" onclick="showTab('p3')">Jam &amp; Timer</button>
    <button class="tab" data-t="p4" onclick="showTab('p4')">Teks &amp; Popup</button>
    <button class="tab" data-t="p5" onclick="showTab('p5')">Video</button>
    <button class="tab" data-t="p6" onclick="showTab('p6')">Sistem</button>
  </div>
</div>

<div class="wrap">
  <!-- TAB 1: DASHBOARD -->
  <div class="pane act" id="p1">
    <div class="card">
      <div class="ct"><span>Power Live</span><span id="batChg" class="pill">PAKAI</span></div>
      <div class="hero">
        <div>
          <div class="bpct" id="batPct">--%</div>
          <div class="bsub"><span id="batVolt">-- V</span> &bull; ADC <span id="batMv">-- mV</span></div>
        </div>
        <div style="text-align:right">
          <div class="slbl">Suhu Chip</div>
          <div class="sval cy" id="chipTemp">--°C</div>
        </div>
      </div>
      <div class="pbar"><div class="pfill" id="batBar"></div></div>
    </div>

    <div class="card">
      <div class="ct"><span>Riwayat Voltase</span><span class="pill" id="histCnt">0 titik</span></div>
      <canvas id="spark" width="320" height="78"></canvas>
    </div>

    <div class="card">
      <div class="ct"><span>Status Hardware</span><span class="pill" id="vidInfo">FPS --</span></div>
      <div class="grid2">
        <div class="stat"><div class="slbl">LittleFS Terpakai</div><div class="sval" style="font-size:14px" id="fsTxt">-- / --</div><div class="pbar"><div class="pfill" id="fsBar"></div></div></div>
        <div class="stat"><div class="slbl">Free RAM</div><div class="sval" style="font-size:15px" id="heapTxt">-- KB</div></div>
        <div class="stat"><div class="slbl">Uptime</div><div class="sval" style="font-size:15px" id="upTxt">--</div></div>
        <div class="stat"><div class="slbl">Mode / Rotasi</div><div class="sval" style="font-size:14px" id="modeTxt">--</div></div>
      </div>
    </div>

    <div class="card">
      <div class="ct"><span>Kontrol Cepat</span></div>
      <div class="grid2">
        <button class="btn sec" style="margin-top:0" onclick="act('next')">Ganti Mode</button>
        <button class="btn warn" style="margin-top:0" onclick="act('sleep')">Sleep Sekarang</button>
        <button class="btn sec" onclick="act('restart')">Restart ESP</button>
        <button class="btn dng" onclick="offWifi()">Matikan Wi-Fi</button>
      </div>
    </div>
  </div>

  <!-- TAB 2: TAMPILAN & TEMA -->
  <div class="pane" id="p2">
    <div class="card">
      <div class="ct"><span>Pilih Mode Aktif</span></div>
      <div class="grid4">
        <button class="mbtn" data-m="0" onclick="setMode(0)">0. Jam Keren</button>
        <button class="mbtn" data-m="1" onclick="setMode(1)">1. HUD Baterai</button>
        <button class="mbtn" data-m="2" onclick="setMode(2)">2. Video MJPEG</button>
        <button class="mbtn" data-m="3" onclick="setMode(3)">3. Custom Teks</button>
        <button class="mbtn" data-m="4" onclick="setMode(4)">4. Arc Reactor</button>
        <button class="mbtn" data-m="5" onclick="setMode(5)">5. Equalizer</button>
        <button class="mbtn" data-m="6" onclick="setMode(6)">6. Badge / ID</button>
        <button class="mbtn" data-m="7" onclick="setMode(7)">7. Timer/SW</button>
      </div>
    </div>

    <div class="card">
      <div class="ct"><span>Rotasi Tombol &amp; Auto-Cycle</span></div>
      <div class="grid2">
        <label class="chk"><input type="checkbox" id="mm0">Jam</label>
        <label class="chk"><input type="checkbox" id="mm1">HUD Baterai</label>
        <label class="chk"><input type="checkbox" id="mm2">Video</label>
        <label class="chk"><input type="checkbox" id="mm3">Teks</label>
        <label class="chk"><input type="checkbox" id="mm4">Reactor</label>
        <label class="chk"><input type="checkbox" id="mm5">Equalizer</label>
        <label class="chk"><input type="checkbox" id="mm6">Badge</label>
        <label class="chk"><input type="checkbox" id="mm7">Timer</label>
      </div>
      <div class="row" style="margin-top:6px"><label>Auto-Cycle Slideshow</label><input class="sw" type="checkbox" id="autoCycle"></div>
      <label>Interval Auto-Cycle (detik)</label>
      <input type="number" id="autoCycleSec" min="5" max="300" value="20">
      <div class="chips">
        <span class="chip" onclick="v('autoCycleSec',10)">10 dtk</span>
        <span class="chip" onclick="v('autoCycleSec',30)">30 dtk</span>
        <span class="chip" onclick="v('autoCycleSec',60)">60 dtk</span>
      </div>
    </div>

    <div class="card">
      <div class="ct"><span>Layar, Orientasi &amp; Background</span></div>
      <label>Kecerahan: <b id="brVal">80%</b></label>
      <input type="range" id="brSlider" min="1" max="100" value="80" oninput="g('brVal').textContent=this.value+'%'" onchange="saveCfg({brightness:this.value})">
      <label>Orientasi Layar</label>
      <select id="rotSel">
        <option value="1">Landscape Normal (240×135)</option>
        <option value="3">Landscape Balik (240×135)</option>
        <option value="0">Portrait Normal (135×240)</option>
        <option value="2">Portrait Balik (135×240)</option>
      </select>
      <label>Aksi 4× Klik Tombol (Putar Orientasi)</label>
      <select id="rotMode">
        <option value="0">2 Arah (Landscape ↔ Portrait)</option>
        <option value="1">4 Arah (0° → 90° → 180° → 270°)</option>
      </select>
      <label>Aksi 5× Klik Tombol</label>
      <select id="btn5Act">
        <option value="0">Lompat Cepat ke HUD Baterai</option>
        <option value="1">Toggle Auto-Cycle ON / OFF</option>
      </select>
      <label>Background Dinamis</label>
      <select id="bgStyle">
        <option value="0">Polos Gelap</option>
        <option value="1">Synthwave Grid</option>
        <option value="2">Matrix Rain</option>
        <option value="3">Starfield Partikel</option>
      </select>
      <div class="row"><label>Invert Warna ST7789</label><input class="sw" type="checkbox" id="invDisp"></div>
      <div class="row"><label>Efek Transisi Wipe / Glitch</label><input class="sw" type="checkbox" id="transFx"></div>
      <div class="row"><label>Style Dark / Night (Layar)</label><input class="sw" type="checkbox" id="uiDark" onchange="saveCfg({uiDarkMode:this.checked?1:0},this.checked?'Mode Dark / Night ON':'Mode Normal Terang')"></div>
    </div>

    <div class="card">
      <div class="ct"><span>Tema &amp; Color Picker</span></div>
      <div class="chips" style="margin-bottom:8px">
        <span class="chip" onclick="preset(0)">Cyber</span>
        <span class="chip" onclick="preset(1)">ROG Red</span>
        <span class="chip" onclick="preset(2)">Matrix</span>
        <span class="chip" onclick="preset(3)">Amber</span>
        <span class="chip" onclick="preset(4)">Gold</span>
        <span class="chip" onclick="preset(5)">Ice</span>
        <span class="chip" onclick="preset(6)">RGB Pelangi</span>
      </div>
      <div class="grid2">
        <div><label>Aksen Utama</label><input type="color" id="colP"></div>
        <div><label>Aksen Sekunder</label><input type="color" id="colS"></div>
        <div><label>Warna Jam</label><input type="color" id="colC"></div>
        <div><label>Warna Teks</label><input type="color" id="colT"></div>
        <div><label>Background</label><input type="color" id="colB"></div>
        <div style="display:flex;align-items:end"><label class="chk" style="width:100%"><input type="checkbox" id="rainbowMode">RGB Cycling</label></div>
      </div>
      <button class="btn" onclick="saveTab2()">Simpan Tampilan &amp; Tema</button>
    </div>
  </div>

  <!-- TAB 3: JAM & TIMER -->
  <div class="pane" id="p3">
    <div class="card">
      <div class="ct"><span>Sinkronisasi Waktu</span></div>
      <button class="btn ok" style="margin-top:0" onclick="syncTimeNow(false)">Sync Otomatis dari Jam HP</button>
      <label>Atur Manual</label>
      <input type="datetime-local" id="manualTime">
      <button class="btn sec" onclick="setManualTime()">Terapkan Jam Manual</button>
      <label>Zona Waktu (UTC Offset Jam)</label>
      <input type="number" id="tzOff" min="-12" max="14" value="7">
      <div class="hint">Jam otomatis tersinkron saat halaman ini dibuka. WIB = 7, WITA = 8, WIT = 9.</div>
    </div>

    <div class="card">
      <div class="ct"><span>Style &amp; Format Jam</span></div>
      <label>Gaya Jam</label>
      <select id="clkStyle">
        <option value="0">Cyber Neon Digital</option>
        <option value="1">Tactical Split Desk</option>
        <option value="2">Analog Mecha</option>
        <option value="3">Night Dim Stealth</option>
      </select>
      <div class="row"><label>Format 24 Jam</label><input class="sw" type="checkbox" id="clk24"></div>
      <div class="row"><label>Tampilkan Detik</label><input class="sw" type="checkbox" id="shSec"></div>
      <div class="row"><label>Tampilkan Tanggal</label><input class="sw" type="checkbox" id="shDate"></div>
      <div class="row"><label>Tampilkan Nama Hari</label><input class="sw" type="checkbox" id="shDay"></div>
      <button class="btn" onclick="saveTab3()">Simpan Setting Jam</button>
    </div>

    <div class="card">
      <div class="ct"><span>NTP Hotspot HP (Opsional)</span></div>
      <div class="row"><label>Aktifkan NTP saat konek</label><input class="sw" type="checkbox" id="ntpEn"></div>
      <label>SSID Hotspot HP</label><input type="text" id="staSsid" maxlength="32" placeholder="Nama Hotspot">
      <label>Password Hotspot</label><input type="password" id="staPass" maxlength="64" placeholder="(Kosongkan jika tak diubah)">
      <div class="grid2">
        <button class="btn sec" onclick="saveNtp()">Simpan NTP</button>
        <button class="btn" onclick="act('sync_ntp')">Sync NTP</button>
      </div>
      <div class="hint">Mode default tetap offline lewat jam HP. NTP hanya dicoba jika tombol di atas ditekan atau saat opsi diaktifkan.</div>
    </div>

    <div class="card">
      <div class="ct"><span>Stopwatch &amp; Countdown Timer</span></div>
      <div class="tmr" id="tmrDisp">00:00</div>
      <label>Mode</label>
      <select id="tmrMode">
        <option value="0">Stopwatch (Hitung Maju)</option>
        <option value="1">Countdown (Hitung Mundur)</option>
      </select>
      <div class="grid2">
        <div><label>Menit</label><input type="number" id="tmrMin" min="0" max="180" value="5"></div>
        <div><label>Detik</label><input type="number" id="tmrSec" min="0" max="59" value="0"></div>
      </div>
      <div class="grid3" style="margin-top:8px">
        <button class="btn ok" style="margin-top:0" onclick="tmrCmd('start')">Start</button>
        <button class="btn warn" style="margin-top:0" onclick="tmrCmd('pause')">Pause</button>
        <button class="btn sec" style="margin-top:0" onclick="tmrCmd('reset')">Reset</button>
      </div>
    </div>
  </div>

  <!-- TAB 4: TEKS, BADGE & POPUP -->
  <div class="pane" id="p4">
    <div class="card">
      <div class="ct"><span>Popup Notifikasi Kilat</span></div>
      <label>Pesan Singkat</label>
      <input type="text" id="popMsg" maxlength="46" placeholder="Misal: CAS DULU!">
      <label>Durasi Tampil (detik)</label>
      <input type="number" id="popSec" min="2" max="15" value="4">
      <button class="btn" onclick="sendPopup()">Tampilkan Popup Sekarang</button>
    </div>

    <div class="card">
      <div class="ct"><span>Custom Teks &amp; Running Text</span></div>
      <label>Teks Utama</label><input type="text" id="txtMain" maxlength="47">
      <label>Sub-Teks</label><input type="text" id="txtSub" maxlength="47">
      <label>Efek Teks</label>
      <select id="txtStyle">
        <option value="0">Running Scroll</option>
        <option value="1">Diam Tengah</option>
        <option value="2">Typewriter</option>
        <option value="3">RGB Glitch Split</option>
        <option value="4">RGB Rainbow Wave</option>
      </select>
      <label>Ukuran Font</label>
      <select id="txtSize">
        <option value="1">Kecil (1×)</option>
        <option value="2">Sedang (2×)</option>
        <option value="3">Besar (3×)</option>
      </select>
      <label>Kecepatan Scroll: <b id="scrVal">4</b></label>
      <input type="range" id="scrSpd" min="1" max="10" value="4" oninput="g('scrVal').textContent=this.value">
      <button class="btn" onclick="saveTab4()">Simpan Teks &amp; Badge</button>
    </div>

    <div class="card">
      <div class="ct"><span>Badge / Nickname Plate</span></div>
      <label>Nickname / ID</label><input type="text" id="bNick" maxlength="23">
      <label>Motto / Keterangan Bebas</label><input type="text" id="bMotto" maxlength="35">
      <label>Status Tag</label><input type="text" id="bTag" maxlength="17">
      <div class="chips">
        <span class="chip" onclick="v('bTag','GAMING')">GAMING</span>
        <span class="chip" onclick="v('bTag','CHARGING')">CHARGING</span>
        <span class="chip" onclick="v('bTag','DO NOT DISTURB')">DND</span>
        <span class="chip" onclick="v('bTag','ON AIR')">ON AIR</span>
        <span class="chip" onclick="v('bTag','AFK')">AFK</span>
      </div>
      <button class="btn sec" onclick="saveTab4()">Simpan Badge</button>
    </div>
  </div>

  <!-- TAB 5: VIDEO / LITTLEFS -->
  <div class="pane" id="p5">
    <div class="card">
      <div class="ct"><span>Upload File .MJPEG (LittleFS)</span><span class="pill" id="fsTxt2">-- / --</span></div>
      <div class="pbar" style="margin:0 0 10px"><div class="pfill" id="fsBar2"></div></div>
      <input type="file" id="vidUpload" accept=".mjpeg,.mjpg" style="width:100%;color:#cfe6ff;font-size:12px">
      <div class="pbar"><div class="pfill" id="upBar"></div></div>
      <div class="hint" id="upStat">Pilih file Baseline MJPEG lalu klik Upload.</div>
      <button class="btn" id="upBtn" onclick="uploadVideo()">Upload ke Flash</button>
      <div class="code">ffmpeg -i in.mp4 -vf "fps=18,scale=240:135" -q:v 7 -pix_fmt yuvj420p out_land.mjpeg</div>
    </div>

    <div class="card">
      <div class="ct"><span>Pengaturan Playback</span></div>
      <label>Mode Putar</label>
      <select id="vidMode">
        <option value="0">Loop 1 Video Aktif</option>
        <option value="1">Playlist (Semua Video)</option>
      </select>
      <label>Target FPS: <b id="fpsVal">18</b></label>
      <input type="range" id="vidFps" min="5" max="30" value="18" oninput="g('fpsVal').textContent=this.value">
      <div class="row"><label>Overlay % Baterai</label><input class="sw" type="checkbox" id="ovBat"></div>
      <div class="row"><label>Overlay Jam Mini</label><input class="sw" type="checkbox" id="ovClk"></div>
      <div class="row"><label>Auto-Pause Video saat Upload</label><input class="sw" type="checkbox" id="autoPauseUp"></div>
      <button class="btn" onclick="saveTab5()">Simpan Setting Video</button>
    </div>

    <div class="card">
      <div class="ct"><span>Daftar File Tersimpan</span><button class="btn sm sec" onclick="loadFiles()">Refresh</button></div>
      <div id="fileList"><div class="hint">Memuat daftar file...</div></div>
    </div>
  </div>

  <!-- TAB 6: BATERAI & SISTEM -->
  <div class="pane" id="p6">
    <div class="card">
      <div class="ct"><span>Kalibrasi Voltase &amp; Pembagi 300kΩ</span></div>
      <label>Voltase Asli (Hasil Multimeter)</label>
      <input type="number" id="calRealV" step="0.01" min="2.5" max="4.5" placeholder="contoh: 3.94">
      <button class="btn ok" onclick="autoCal()">Hitung &amp; Simpan Kalibrasi</button>
      <div class="grid2" style="margin-top:6px">
        <div><label>Pengali Manual</label><input type="number" id="calFac" step="0.001" min="0.5" max="1.5"></div>
        <div><label>Peringatan Low (%)</label><input type="number" id="lowPct" min="0" max="50"></div>
        <div><label>R1 Atas (Ohm)</label><input type="number" id="r1Ohm" step="1000"></div>
        <div><label>R2 Bawah (Ohm)</label><input type="number" id="r2Ohm" step="1000"></div>
        <div><label>Vmin 0% (V)</label><input type="number" id="vMin" step="0.01"></div>
        <div><label>Vmax 100% (V)</label><input type="number" id="vMax" step="0.01"></div>
      </div>
      <div class="row"><label>Kedip Merah saat Low-Bat</label><input class="sw" type="checkbox" id="lowBlk"></div>
      <div class="row"><label>Tampilkan ADC mV di HUD</label><input class="sw" type="checkbox" id="shAdc"></div>
      <button class="btn" onclick="saveBat()">Simpan Parameter Baterai</button>
    </div>

    <div class="card">
      <div class="ct"><span>Wi-Fi AP &amp; Manajemen Daya</span></div>
      <label>Nama Wi-Fi (SSID AP)</label><input type="text" id="apSsid" maxlength="32">
      <label>Password AP (min 8 char, kosong = tetap)</label><input type="password" id="apPass" maxlength="64" placeholder="••••••••">
      <label>Auto-Off Wi-Fi</label>
      <select id="wifiOff">
        <option value="0">Manual (Tetap Nyala)</option>
        <option value="1">1 Menit</option>
        <option value="3">3 Menit</option>
        <option value="5">5 Menit</option>
        <option value="10">10 Menit</option>
      </select>
      <label>Auto-Sleep Layar Nganggur (menit, 0 = Off)</label>
      <input type="number" id="autoSleep" min="0" max="240" value="0">
      <button class="btn" onclick="saveSys()">Simpan Wi-Fi &amp; Daya</button>
      <div class="hint">Jika lupa SSID/password baru, tahan tombol fisik ≥7 detik lalu lepas untuk reset Wi-Fi ke default.</div>
    </div>

    <div class="card">
      <div class="ct"><span>Backup, Restore &amp; Reset</span></div>
      <button class="btn sec" style="margin-top:0" onclick="backupCfg()">Download Backup (.json)</button>
      <label>Restore dari File (.json)</label>
      <input type="file" id="rstFile" accept=".json" style="width:100%;font-size:12px;color:#cfe6ff">
      <button class="btn sec" onclick="restoreCfg()">Upload &amp; Restore Config</button>
      <button class="btn dng" onclick="factoryReset()">Factory Reset Semua Pengaturan</button>
    </div>
  </div>
</div>

<div id="toast"></div>

<script>
const g=id=>document.getElementById(id);
const v=(id,val)=>{if(g(id))g(id).value=val;};
const MODE_NAMES=['Jam','HUD Bat','Video','Teks','Reactor','EQ','Badge','Timer'];
let isUploading=false, autoSynced=false, lastHist=[], curVid='';

function toast(msg,err){
  const t=g('toast');
  t.textContent=msg;
  t.style.borderColor=err?'var(--rd)':'var(--cy)';
  t.classList.add('show');
  clearTimeout(window._tt);
  window._tt=setTimeout(()=>t.classList.remove('show'),2400);
}
function showTab(id){
  document.querySelectorAll('.pane').forEach(p=>p.classList.remove('act'));
  document.querySelectorAll('.tab').forEach(b=>b.classList.toggle('act',b.dataset.t===id));
  g(id).classList.add('act');
  if(id==='p5')loadFiles();
}
function fmtBytes(b){
  if(b>=1048576)return (b/1048576).toFixed(2)+' MB';
  return Math.round(b/1024)+' KB';
}
function fmtUp(s){
  const h=Math.floor(s/3600),m=Math.floor((s%3600)/60),sc=s%60;
  return (h?h+'j ':'')+m+'m '+sc+'d';
}
function fmtTmr(ms){
  const tot=Math.max(0,Math.floor(ms/1000));
  const m=Math.floor(tot/60),s=tot%60;
  return String(m).padStart(2,'0')+':'+String(s).padStart(2,'0');
}
async function postForm(url,obj){
  const p=new URLSearchParams();
  for(const k in obj){if(obj[k]!==undefined&&obj[k]!==null)p.append(k,String(obj[k]));}
  const r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:p.toString()});
  if(!r.ok)throw new Error('HTTP '+r.status);
  return r;
}
async function saveCfg(obj,msg){
  try{
    const r=await postForm('/api/cfg',obj);
    const d=await r.json();
    applyCfgUI(d);
    toast(msg||'Tersimpan');
    return d;
  }catch(e){toast('Gagal simpan',1);}
}
function applyCfgUI(c){
  if(!c)return;
  document.querySelectorAll('.mbtn').forEach(b=>b.classList.toggle('act',Number(b.dataset.m)===Number(c.activeMode)));
  for(let i=0;i<8;i++){const el=g('mm'+i);if(el)el.checked=!!((c.modeMask>>i)&1);}
  g('autoCycle').checked=!!c.autoCycle;
  v('autoCycleSec',c.autoCycleSec);
  v('brSlider',c.brightness);g('brVal').textContent=c.brightness+'%';
  v('rotSel',c.rotation);v('rotMode',c.rotMode);v('btn5Act',c.btn5Action);
  v('bgStyle',c.bgStyle);
  g('invDisp').checked=!!c.invertDisplay;
  g('transFx').checked=!!c.transFx;
  g('uiDark').checked=!!c.uiDarkMode;
  v('colP',c.colPrimary);v('colS',c.colSecondary);v('colC',c.colClock);
  v('colT',c.colText);v('colB',c.colBg);
  g('rainbowMode').checked=!!c.rainbowMode;

  v('clkStyle',c.clockStyle);
  g('clk24').checked=!!c.clock24h;
  g('shSec').checked=!!c.showSeconds;
  g('shDate').checked=!!c.showDate;
  g('shDay').checked=!!c.showDay;
  v('tzOff',c.tzOffsetHours);
  g('ntpEn').checked=!!c.ntpEnabled;
  v('staSsid',c.staSsid||'');

  v('txtMain',c.textMain||'');v('txtSub',c.textSub||'');
  v('txtStyle',c.textStyle);v('txtSize',c.textSize);
  v('scrSpd',c.scrollSpeed);g('scrVal').textContent=c.scrollSpeed;
  v('popSec',c.popupSec);
  v('bNick',c.badgeNick||'');v('bMotto',c.badgeMotto||'');v('bTag',c.badgeTag||'');

  curVid=c.videoFile||'';
  v('vidMode',c.videoMode);
  v('vidFps',c.videoFps);g('fpsVal').textContent=c.videoFps;
  g('ovBat').checked=!!(c.videoOverlay&1);
  g('ovClk').checked=!!(c.videoOverlay&2);
  g('autoPauseUp').checked=!!c.autoPauseUpload;

  v('calFac',c.calFactor);v('r1Ohm',c.r1Ohm);v('r2Ohm',c.r2Ohm);
  v('vMin',c.vMin);v('vMax',c.vMax);v('lowPct',c.lowBatPct);
  g('lowBlk').checked=!!c.lowBatBlink;
  g('shAdc').checked=!!c.showAdcMv;
  v('apSsid',c.apSsid||'');
  v('wifiOff',c.wifiAutoOffMin);
  v('autoSleep',c.autoSleepMin);
}
function setMode(m){saveCfg({activeMode:m},'Mode: '+MODE_NAMES[m]);}
function preset(idx){saveCfg({themePreset:idx},'Tema diterapkan');}
function saveTab2(){
  let mask=0;
  for(let i=0;i<8;i++)if(g('mm'+i).checked)mask|=(1<<i);
  if(!mask){toast('Minimal 1 mode aktif',1);return;}
  saveCfg({
    modeMask:mask,
    autoCycle:g('autoCycle').checked?1:0,
    autoCycleSec:g('autoCycleSec').value,
    brightness:g('brSlider').value,
    rotation:g('rotSel').value,
    rotMode:g('rotMode').value,
    btn5Action:g('btn5Act').value,
    bgStyle:g('bgStyle').value,
    invertDisplay:g('invDisp').checked?1:0,
    transFx:g('transFx').checked?1:0,
    uiDarkMode:g('uiDark').checked?1:0,
    rainbowMode:g('rainbowMode').checked?1:0,
    colPrimary:g('colP').value,
    colSecondary:g('colS').value,
    colClock:g('colC').value,
    colText:g('colT').value,
    colBg:g('colB').value
  },'Tampilan & Tema disimpan');
}
function saveTab3(){
  saveCfg({
    clockStyle:g('clkStyle').value,
    clock24h:g('clk24').checked?1:0,
    showSeconds:g('shSec').checked?1:0,
    showDate:g('shDate').checked?1:0,
    showDay:g('shDay').checked?1:0,
    tzOffsetHours:g('tzOff').value
  },'Setting jam disimpan');
}
function saveNtp(){
  const o={ntpEnabled:g('ntpEn').checked?1:0,staSsid:g('staSsid').value};
  if(g('staPass').value.length>0)o.staPass=g('staPass').value;
  saveCfg(o,'Setting NTP disimpan');
  v('staPass','');
}
function saveTab4(){
  saveCfg({
    textMain:g('txtMain').value,
    textSub:g('txtSub').value,
    textStyle:g('txtStyle').value,
    textSize:g('txtSize').value,
    scrollSpeed:g('scrSpd').value,
    popupSec:g('popSec').value,
    badgeNick:g('bNick').value,
    badgeMotto:g('bMotto').value,
    badgeTag:g('bTag').value
  },'Teks & Badge disimpan');
}
function saveTab5(){
  const ov=(g('ovBat').checked?1:0)|(g('ovClk').checked?2:0);
  saveCfg({
    videoMode:g('vidMode').value,
    videoFps:g('vidFps').value,
    videoOverlay:ov,
    autoPauseUpload:g('autoPauseUp').checked?1:0
  },'Setting video disimpan');
}
function saveBat(){
  saveCfg({
    calFactor:g('calFac').value,
    r1Ohm:g('r1Ohm').value,
    r2Ohm:g('r2Ohm').value,
    vMin:g('vMin').value,
    vMax:g('vMax').value,
    lowBatPct:g('lowPct').value,
    lowBatBlink:g('lowBlk').checked?1:0,
    showAdcMv:g('shAdc').checked?1:0
  },'Parameter baterai disimpan');
}
function saveSys(){
  const pw=g('apPass').value;
  if(pw.length>0&&pw.length<8){toast('Password minimal 8 karakter',1);return;}
  const o={apSsid:g('apSsid').value,wifiAutoOffMin:g('wifiOff').value,autoSleepMin:g('autoSleep').value};
  if(pw.length>=8)o.apPass=pw;
  saveCfg(o,'Wi-Fi & Daya disimpan (berlaku saat AP restart)');
  v('apPass','');
}
async function autoCal(){
  const rv=parseFloat(g('calRealV').value);
  if(!rv||rv<2.5||rv>4.5){toast('Isi voltase 2.5 - 4.5 V',1);return;}
  try{
    const r=await postForm('/api/calibrate',{realV:rv});
    const d=await r.json();
    if(d.calFactor){v('calFac',d.calFactor);toast('Kalibrasi OK: '+d.calFactor);}
  }catch(e){toast('Kalibrasi gagal',1);}
}
async function syncTimeNow(silent){
  try{
    await postForm('/api/time',{epoch:Math.floor(Date.now()/1000)});
    if(!silent)toast('Jam tersinkron dari HP');
  }catch(e){if(!silent)toast('Gagal sync jam',1);}
}
async function setManualTime(){
  const val=g('manualTime').value;
  if(!val){toast('Pilih tanggal & jam dulu',1);return;}
  const ep=Math.floor(new Date(val).getTime()/1000);
  if(!ep||isNaN(ep)){toast('Format waktu tidak valid',1);return;}
  try{
    await postForm('/api/time',{epoch:ep,tz:g('tzOff').value});
    toast('Jam manual diset');
  }catch(e){toast('Gagal set jam',1);}
}
async function sendPopup(){
  const m=g('popMsg').value.trim();
  if(!m){toast('Tulis pesan dulu',1);return;}
  try{
    await postForm('/api/popup',{msg:m,sec:g('popSec').value});
    toast('Popup dikirim ke layar');
  }catch(e){toast('Gagal kirim popup',1);}
}
async function tmrCmd(cmd){
  try{
    await postForm('/api/timer',{cmd:cmd,cd:g('tmrMode').value,min:g('tmrMin').value,sec:g('tmrSec').value});
    pollStatus();
  }catch(e){toast('Timer error',1);}
}
async function act(name){
  try{
    await postForm('/api/action',{do:name});
    toast('Perintah: '+name);
  }catch(e){toast('Gagal kirim perintah',1);}
}
function offWifi(){if(confirm('Matikan Wi-Fi AP sekarang?'))act('wifi_off');}
function factoryReset(){if(confirm('Reset semua pengaturan ke default & restart?'))act('factory');}

async function loadFiles(){
  try{
    const r=await fetch('/api/files');
    const d=await r.json();
    const pct=d.total>0?Math.min(100,Math.round(d.used*100/d.total)):0;
    g('fsTxt2').textContent=fmtBytes(d.used)+' / '+fmtBytes(d.total);
    g('fsBar2').style.width=pct+'%';
    const box=g('fileList');
    box.innerHTML='';
    if(!d.files||!d.files.length){
      box.innerHTML='<div class="hint">Belum ada file .mjpeg tersimpan.</div>';
      return;
    }
    d.files.forEach(f=>{
      const row=document.createElement('div');
      row.className='fitem'+(f.name===curVid?' act':'');
      const info=document.createElement('div');
      const nm=document.createElement('div');nm.className='fname';nm.textContent=f.name;
      const sz=document.createElement('div');sz.className='fsize';sz.textContent=fmtBytes(f.size)+(f.name===curVid?' • AKTIF':'');
      info.appendChild(nm);info.appendChild(sz);
      const ac=document.createElement('div');ac.className='fact';
      const bp=document.createElement('button');bp.className='btn sm';bp.textContent='Putar';
      bp.onclick=()=>selectFile(f.name);
      const bd=document.createElement('button');bd.className='btn sm dng';bd.textContent='Hapus';
      bd.onclick=()=>delFile(f.name);
      ac.appendChild(bp);ac.appendChild(bd);
      row.appendChild(info);row.appendChild(ac);
      box.appendChild(row);
    });
  }catch(e){}
}
async function selectFile(name){
  try{
    await postForm('/api/file/select',{name:name});
    curVid=name;toast('Aktif: '+name);loadFiles();
  }catch(e){toast('Gagal pilih file',1);}
}
async function delFile(name){
  if(!confirm('Hapus '+name+'?'))return;
  try{
    await postForm('/api/file/delete',{name:name});
    toast('Terhapus: '+name);loadFiles();
  }catch(e){toast('Gagal hapus',1);}
}
function uploadVideo(){
  const inp=g('vidUpload');
  if(!inp.files.length){toast('Pilih file .mjpeg dulu',1);return;}
  const f=inp.files[0];
  isUploading=true;
  g('upBtn').disabled=true;
  g('upBar').style.width='0%';
  g('upStat').textContent='Mengunggah '+f.name+' ('+fmtBytes(f.size)+')...';
  const fd=new FormData();
  fd.append('file',f,f.name);
  const xhr=new XMLHttpRequest();
  xhr.open('POST','/api/upload',true);
  xhr.upload.onprogress=e=>{
    if(e.lengthComputable){
      const p=Math.round(e.loaded*100/e.total);
      g('upBar').style.width=p+'%';
      g('upStat').textContent='Upload '+p+'% ('+fmtBytes(e.loaded)+' / '+fmtBytes(e.total)+')';
    }
  };
  xhr.onload=()=>{
    isUploading=false;g('upBtn').disabled=false;
    if(xhr.status===200){
      g('upBar').style.width='100%';
      g('upStat').textContent='Selesai! '+f.name+' tersimpan.';
      toast('Upload selesai');
      inp.value='';
      loadFiles();
    }else{
      g('upStat').textContent='Gagal: '+xhr.responseText;
      toast('Upload gagal',1);
    }
  };
  xhr.onerror=()=>{
    isUploading=false;g('upBtn').disabled=false;
    g('upStat').textContent='Koneksi terputus saat upload.';
    toast('Upload error',1);
  };
  xhr.send(fd);
}

async function backupCfg(){
  try{
    const r=await fetch('/api/cfg');
    const txt=await r.text();
    const a=document.createElement('a');
    a.href=URL.createObjectURL(new Blob([txt],{type:'application/json'}));
    a.download='c3hud_config.json';
    a.click();
    toast('Backup diunduh');
  }catch(e){toast('Gagal backup',1);}
}
function restoreCfg(){
  const inp=g('rstFile');
  if(!inp.files.length){toast('Pilih file .json dulu',1);return;}
  const rd=new FileReader();
  rd.onload=async ()=>{
    try{
      const o=JSON.parse(rd.result);
      await saveCfg(o,'Config di-restore');
    }catch(e){toast('File JSON tidak valid',1);}
  };
  rd.readAsText(inp.files[0]);
}

function drawSpark(arr){
  const cv=g('spark'),ctx=cv.getContext('2d');
  const w=cv.width,h=cv.height;
  ctx.clearRect(0,0,w,h);
  if(!arr||arr.length<2){
    ctx.fillStyle='#5c708a';ctx.font='11px sans-serif';
    ctx.fillText('Menunggu data grafik...',12,h/2+4);return;
  }
  let mn=Math.min(...arr),mx=Math.max(...arr);
  if(mx-mn<0.06){mn-=0.03;mx+=0.03;}
  ctx.strokeStyle='#152233';ctx.lineWidth=1;
  for(let y=1;y<3;y++){ctx.beginPath();ctx.moveTo(0,y*h/3);ctx.lineTo(w,y*h/3);ctx.stroke();}
  const pad=8;
  ctx.beginPath();
  arr.forEach((val,i)=>{
    const x=pad+(i/(arr.length-1))*(w-pad*2);
    const y=h-pad-((val-mn)/(mx-mn))*(h-pad*2);
    i?ctx.lineTo(x,y):ctx.moveTo(x,y);
  });
  ctx.strokeStyle='#00e5ff';ctx.lineWidth=2;ctx.stroke();
  ctx.fillStyle='#7c90ad';ctx.font='10px sans-serif';
  ctx.fillText(mx.toFixed(2)+'V',4,11);
  ctx.fillText(mn.toFixed(2)+'V',4,h-3);
}

async function pollStatus(){
  if(isUploading)return;
  try{
    const r=await fetch('/api/status');
    const d=await r.json();
    g('connDot').classList.remove('off');
    g('batPct').textContent=d.pct+'%';
    g('batPct').style.color=d.pct<=15?'var(--rd)':(d.pct<=40?'var(--wn)':'var(--ok)');
    g('batVolt').textContent=Number(d.v).toFixed(2)+' V';
    g('batMv').textContent=Math.round(d.mv)+' mV';
    g('batBar').style.width=Math.max(0,Math.min(100,d.pct))+'%';
    g('batChg').textContent=d.chg?'NGECAS ⚡':'PAKAI';
    g('batChg').style.color=d.chg?'var(--ok)':'var(--mut)';
    g('chipTemp').textContent=Number(d.temp).toFixed(1)+'°C';
    const fp=d.fsTotal>0?Math.min(100,Math.round(d.fsUsed*100/d.fsTotal)):0;
    g('fsTxt').textContent=fmtBytes(d.fsUsed)+' / '+fmtBytes(d.fsTotal);
    g('fsBar').style.width=fp+'%';
    g('heapTxt').textContent=Math.round(d.heap/1024)+' KB';
    g('upTxt').textContent=fmtUp(d.uptime||0);
    g('modeTxt').textContent=(MODE_NAMES[d.mode]||d.mode)+' • R'+d.rot;
    g('vidInfo').textContent='FPS '+(d.fps||0);
    if(d.clkValid&&d.epoch){
      const dt=new Date((d.epoch+(Number(g('tzOff').value||7)*3600))*1000);
      g('clkBadge').textContent=String(dt.getUTCHours()).padStart(2,'0')+':'+String(dt.getUTCMinutes()).padStart(2,'0')+':'+String(dt.getUTCSeconds()).padStart(2,'0');
    }else{g('clkBadge').textContent='BELUM SYNC';}
    g('tmrDisp').textContent=fmtTmr(d.tmrMs||0);
    if(d.hist){lastHist=d.hist;g('histCnt').textContent=d.hist.length+' titik';drawSpark(d.hist);}
    document.querySelectorAll('.mbtn').forEach(b=>b.classList.toggle('act',Number(b.dataset.m)===Number(d.mode)));
  }catch(e){g('connDot').classList.add('off');}
}

async function init(){
  try{
    const r=await fetch('/api/cfg');
    applyCfgUI(await r.json());
  }catch(e){}
  if(!autoSynced){autoSynced=true;await syncTimeNow(true);}
  pollStatus();
  setInterval(pollStatus,2000);
}
window.addEventListener('load',init);
</script>
</body>
</html>
)rawliteral";
