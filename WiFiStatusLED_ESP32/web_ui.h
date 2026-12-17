#pragma once

#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="de">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="color-scheme" content="light dark">
  <title>ESP32 LED-Dashboard</title>
  <style>
    :root {
      --bg-light: #f4f6f9;
      --bg-dark: #0f141b;
      --surface-light: #ffffff;
      --surface-dark: #18202c;
      --surface-muted-light: #eef2f7;
      --surface-muted-dark: #202a38;
      --border-light: #d7dfe9;
      --border-dark: #2d3a4d;
      --text-light: #111827;
      --text-dark: #eef2f7;
      --muted-light: #4b5563;
      --muted-dark: #9ca3af;
      --accent-light: #005fcc;
      --accent-dark: #4da3ff;
      --accent-contrast-light: #ffffff;
      --accent-contrast-dark: #071526;
      --track-light: #cbd5e1;
      --track-dark: #374151;
      --ok-light: #15803d;
      --ok-dark: #4ade80;
      --warn-light: #b45309;
      --warn-dark: #fbbf24;
      --err-light: #b91c1c;
      --err-dark: #f87171;

      --bg: var(--bg-light);
      --surface: var(--surface-light);
      --surface-muted: var(--surface-muted-light);
      --border: var(--border-light);
      --text: var(--text-light);
      --muted: var(--muted-light);
      --accent: var(--accent-light);
      --accent-contrast: var(--accent-contrast-light);
      --track: var(--track-light);
      --ok: var(--ok-light);
      --warn: var(--warn-light);
      --err: var(--err-light);

      @media (prefers-color-scheme: dark) {
        --bg: var(--bg-dark);
        --surface: var(--surface-dark);
        --surface-muted: var(--surface-muted-dark);
        --border: var(--border-dark);
        --text: var(--text-dark);
        --muted: var(--muted-dark);
        --accent: var(--accent-dark);
        --accent-contrast: var(--accent-contrast-dark);
        --track: var(--track-dark);
        --ok: var(--ok-dark);
        --warn: var(--warn-dark);
        --err: var(--err-dark);
      }

      @supports (color: light-dark(white, black)) {
        --bg: light-dark(var(--bg-light), var(--bg-dark));
        --surface: light-dark(var(--surface-light), var(--surface-dark));
        --surface-muted: light-dark(var(--surface-muted-light), var(--surface-muted-dark));
        --border: light-dark(var(--border-light), var(--border-dark));
        --text: light-dark(var(--text-light), var(--text-dark));
        --muted: light-dark(var(--muted-light), var(--muted-dark));
        --accent: light-dark(var(--accent-light), var(--accent-dark));
        --accent-contrast: light-dark(var(--accent-contrast-light), var(--accent-contrast-dark));
        --track: light-dark(var(--track-light), var(--track-dark));
        --ok: light-dark(var(--ok-light), var(--ok-dark));
        --warn: light-dark(var(--warn-light), var(--warn-dark));
        --err: light-dark(var(--err-light), var(--err-dark));
      }

      color-scheme: light dark;
      accent-color: var(--accent);
      font-family: system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
    }

    *, *::before, *::after {
      box-sizing: border-box;
    }

    body {
      margin: 0;
      padding: clamp(1rem, 2.5vw, 2rem);
      background: var(--bg);
      color: var(--text);
      line-height: 1.5;
    }

    .app {
      max-width: 780px;
      margin: 0 auto;
      display: grid;
      gap: 1.25rem;
    }

    .card {
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: 14px;
      padding: clamp(1rem, 2.5vw, 1.5rem);
      box-shadow: 0 2px 10px rgb(0 0 0 / 0.05);
    }

    .header {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      justify-content: space-between;
      gap: 1rem;
    }

    .title-group h1 {
      margin: 0;
      font-size: clamp(1.25rem, 2.5vw, 1.6rem);
      line-height: 1.25;
    }

    .subtitle {
      margin: 0.25rem 0 0;
      color: var(--muted);
      font-size: 0.92rem;
    }

    .status-cluster {
      display: flex;
      align-items: center;
      gap: 1rem;
      flex-wrap: wrap;
    }

    .badge {
      display: inline-flex;
      align-items: center;
      gap: 0.45rem;
      padding: 0.35rem 0.75rem;
      border-radius: 999px;
      font-size: 0.85rem;
      font-weight: 600;
      background: var(--surface-muted);
      border: 1px solid var(--border);
    }

    .dot {
      width: 0.6rem;
      height: 0.6rem;
      border-radius: 50%;
      background: var(--ok);
    }

    .badge[data-online="false"] .dot {
      background: var(--err);
    }

    .led-preview-wrap {
      display: flex;
      align-items: center;
      gap: 0.65rem;
      padding: 0.4rem 0.8rem;
      border-radius: 10px;
      background: var(--surface-muted);
      border: 1px solid var(--border);
    }

    .led-orb {
      width: 22px;
      height: 22px;
      border-radius: 50%;
      border: 1px solid var(--border);
      background: #1e293b;
      transition: box-shadow 80ms linear, background-color 80ms linear;
    }

    .led-readout {
      font-size: 0.85rem;
      font-variant-numeric: tabular-nums;
      color: var(--muted);
    }

    h2 {
      margin: 0 0 1rem;
      font-size: 1.08rem;
    }

    .mode-group {
      display: grid;
      grid-template-columns: repeat(3, minmax(0, 1fr));
      gap: 0.5rem;
      margin-bottom: 1.25rem;
    }

    .mode-btn {
      appearance: none;
      border: 1px solid var(--border);
      background: var(--surface-muted);
      color: var(--text);
      padding: 0.65rem 0.75rem;
      border-radius: 10px;
      font: inherit;
      font-size: 0.92rem;
      font-weight: 600;
      cursor: pointer;
      min-block-size: 2.5rem;
      transition: background-color 120ms ease, border-color 120ms ease, color 120ms ease;
    }

    .mode-btn[aria-pressed="true"] {
      background: var(--accent);
      border-color: var(--accent);
      color: var(--accent-contrast);
    }

    .mode-btn:focus-visible,
    .action-btn:focus-visible {
      outline: 2px solid var(--accent);
      outline-offset: 3px;
    }

    .control-row {
      display: grid;
      gap: 0.25rem;
      margin-bottom: 1rem;
    }

    .control-row:last-child {
      margin-bottom: 0;
    }

    .control-header {
      display: flex;
      justify-content: space-between;
      align-items: baseline;
      gap: 0.75rem;
      flex-wrap: wrap;
    }

    .control-header label {
      font-weight: 600;
      font-size: 0.95rem;
    }

    .control-value {
      font-variant-numeric: tabular-nums;
      font-size: 0.9rem;
      color: var(--muted);
    }

    .range-ends {
      display: flex;
      justify-content: space-between;
      font-size: 0.78rem;
      color: var(--muted);
      margin-top: -0.25rem;
    }

    input[type="range"] {
      --slider-track-size: 0.5rem;
      --slider-thumb-size: 1.25rem;
      --slider-track-radius: 999px;
      --slider-thumb-radius: 50%;
      --slider-track-color: var(--track);
      --slider-fill-color: var(--accent);
      --slider-thumb-color: var(--accent);
      --slider-direction: to right;
      --attr-min: 0;
      --attr-max: 100;
      --control-value: 40;
      --slider-progress: calc(
        progress(var(--control-value), var(--attr-min), var(--attr-max)) * 100%
      );

      appearance: none;
      inline-size: 100%;
      block-size: 2.5rem;
      margin: 0;
      padding: 0;
      border: 0;
      border-radius: 0;
      background: transparent;
      cursor: pointer;
    }

    @supports not (opacity: progress(1, 0, 100)) {
      input[type="range"] {
        --slider-progress: calc(
          (var(--control-value) - var(--attr-min)) /
          (var(--attr-max) - var(--attr-min)) * 100%
        );
      }
    }

    input[type="range"]::-webkit-slider-runnable-track {
      block-size: var(--slider-track-size);
      border: 0;
      border-radius: var(--slider-track-radius);
      background: linear-gradient(
        var(--slider-direction),
        var(--slider-fill-color) var(--slider-progress),
        var(--slider-track-color) var(--slider-progress)
      );
    }

    input[type="range"]::-webkit-slider-thumb {
      -webkit-appearance: none;
      appearance: none;
      inline-size: var(--slider-thumb-size);
      block-size: var(--slider-thumb-size);
      margin-block-start: calc((var(--slider-track-size) - var(--slider-thumb-size)) / 2);
      border: 0;
      border-radius: var(--slider-thumb-radius);
      background: var(--slider-thumb-color);
    }

    input[type="range"]::-moz-range-track {
      block-size: var(--slider-track-size);
      border: 0;
      border-radius: var(--slider-track-radius);
      background: var(--slider-track-color);
    }

    input[type="range"]::-moz-range-progress {
      block-size: var(--slider-track-size);
      border-radius: var(--slider-track-radius);
      background: var(--slider-fill-color);
    }

    input[type="range"]::-moz-range-thumb {
      inline-size: var(--slider-thumb-size);
      block-size: var(--slider-thumb-size);
      border: 0;
      border-radius: var(--slider-thumb-radius);
      background: var(--slider-thumb-color);
    }

    input[type="range"]:focus-visible {
      outline: 2px solid var(--slider-fill-color);
      outline-offset: 4px;
    }

    .metrics-grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(175px, 1fr));
      gap: 0.75rem;
    }

    .metric {
      background: var(--surface-muted);
      border: 1px solid var(--border);
      border-radius: 10px;
      padding: 0.75rem 0.9rem;
    }

    .metric-label {
      font-size: 0.78rem;
      color: var(--muted);
      margin-bottom: 0.2rem;
    }

    .metric-value {
      font-size: 0.96rem;
      font-weight: 600;
      font-variant-numeric: tabular-nums;
      word-break: break-word;
    }

    .metric-sub {
      font-size: 0.78rem;
      color: var(--muted);
      margin-top: 0.15rem;
      font-variant-numeric: tabular-nums;
    }

    .rssi-bar {
      height: 6px;
      border-radius: 999px;
      background: var(--track);
      margin-top: 0.45rem;
      overflow: hidden;
    }

    .rssi-fill {
      height: 100%;
      width: 0%;
      border-radius: 999px;
      background: var(--ok);
      transition: width 250ms ease;
    }

    .speedtest-bar {
      margin-top: 1rem;
      padding-top: 1rem;
      border-top: 1px solid var(--border);
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      justify-content: space-between;
      gap: 0.75rem;
    }

    .action-btn {
      appearance: none;
      border: 1px solid var(--accent);
      background: var(--accent);
      color: var(--accent-contrast);
      padding: 0.6rem 1rem;
      border-radius: 10px;
      font: inherit;
      font-size: 0.9rem;
      font-weight: 600;
      cursor: pointer;
      min-block-size: 2.5rem;
    }

    .action-btn:disabled {
      opacity: 0.65;
      cursor: wait;
    }

    .save-note {
      font-size: 0.82rem;
      color: var(--muted);
      margin-top: 0.75rem;
    }
  </style>
</head>
<body>
  <main class="app">
    <section class="card header">
      <div class="title-group">
        <h1>ESP32 LED-Dashboard</h1>
        <p class="subtitle">Pin D25 (GPIO 25) · Hardware-PWM &amp; WLAN-Diagnose</p>
      </div>
      <div class="status-cluster">
        <div class="led-preview-wrap" title="Live-Vorschau der eingestellten PWM-Helligkeit">
          <span class="led-orb" id="led-orb" aria-hidden="true"></span>
          <span class="led-readout" id="led-readout">PWM: -- %</span>
        </div>
        <div class="badge" id="conn-badge" data-online="true">
          <span class="dot" aria-hidden="true"></span>
          <span id="conn-text">Verbunden</span>
        </div>
      </div>
    </section>

    <section class="card">
      <h2>LED-Steuerung</h2>

      <div class="mode-group" role="group" aria-label="LED-Modus">
        <button type="button" class="mode-btn" data-mode="pulse" aria-pressed="true">Pulsieren</button>
        <button type="button" class="mode-btn" data-mode="solid" aria-pressed="false">Dauerlicht</button>
        <button type="button" class="mode-btn" data-mode="off" aria-pressed="false">Aus</button>
      </div>

      <div class="control-row">
        <div class="control-header">
          <label for="brightness-slider">Maximale Helligkeit</label>
          <span class="control-value" id="brightness-label">40 % (max. PWM 102/255)</span>
        </div>
        <input type="range" id="brightness-slider" min="5" max="100" step="1" value="40" aria-valuetext="40 Prozent">
        <div class="range-ends">
          <span>5 % (sehr dezent)</span>
          <span>100 % (voll)</span>
        </div>
      </div>

      <div class="control-row">
        <div class="control-header">
          <label for="speed-slider">Pulsier-Geschwindigkeit</label>
          <span class="control-value" id="speed-label">2,40 s / Zyklus (0,42 Hz)</span>
        </div>
        <input type="range" id="speed-slider" min="400" max="5000" step="50" value="3000" aria-valuetext="2,40 Sekunden pro Zyklus">
        <div class="range-ends">
          <span>Langsam (5,0 s)</span>
          <span>Schnell (0,4 s)</span>
        </div>
      </div>

      <p class="save-note" id="sync-note">Alle Einstellungen gelten sofort und bleiben wie die WLAN-Daten nur im RAM.</p>
    </section>

    <section class="card">
      <h2>WLAN-Eigenschaften &amp; Durchsatz</h2>
      <div class="metrics-grid">
        <div class="metric">
          <div class="metric-label">WLAN-Netzwerk (SSID)</div>
          <div class="metric-value" id="m-ssid">--</div>
          <div class="metric-sub" id="m-phy">--</div>
        </div>
        <div class="metric">
          <div class="metric-label">Signalstärke (RSSI)</div>
          <div class="metric-value" id="m-rssi">-- dBm</div>
          <div class="metric-sub" id="m-rssi-qual">--</div>
          <div class="rssi-bar"><div class="rssi-fill" id="rssi-fill"></div></div>
        </div>
        <div class="metric">
          <div class="metric-label">IP-Adresse &amp; Gateway</div>
          <div class="metric-value" id="m-ip">--</div>
          <div class="metric-sub" id="m-gw">Gateway: --</div>
        </div>
        <div class="metric">
          <div class="metric-label">MAC &amp; Access Point</div>
          <div class="metric-value" id="m-mac">--</div>
          <div class="metric-sub" id="m-bssid">BSSID: --</div>
        </div>
        <div class="metric">
          <div class="metric-label">Live-Latenz (RTT)</div>
          <div class="metric-value" id="m-rtt">-- ms</div>
          <div class="metric-sub" id="m-uptime">Laufzeit: --</div>
        </div>
        <div class="metric">
          <div class="metric-label">Freier Arbeitsspeicher</div>
          <div class="metric-value" id="m-heap">-- KB</div>
          <div class="metric-sub" id="m-pin">GPIO 25 (5 kHz · 8-Bit)</div>
        </div>
      </div>

      <div class="speedtest-bar">
        <div>
          <div class="metric-label">Gemessener Datendurchsatz (ESP32 → Desktop)</div>
          <div class="metric-value" id="speedtest-result">Noch nicht gemessen</div>
        </div>
        <button type="button" class="action-btn" id="speedtest-btn">Durchsatz messen (128 KB)</button>
      </div>
    </section>
  </main>

  <script>
    const brightnessSlider = document.getElementById('brightness-slider');
    const speedSlider = document.getElementById('speed-slider');
    const brightnessLabel = document.getElementById('brightness-label');
    const speedLabel = document.getElementById('speed-label');
    const modeButtons = Array.from(document.querySelectorAll('.mode-btn'));
    const ledOrb = document.getElementById('led-orb');
    const ledReadout = document.getElementById('led-readout');
    const connBadge = document.getElementById('conn-badge');
    const connText = document.getElementById('conn-text');
    const syncNote = document.getElementById('sync-note');
    const speedtestBtn = document.getElementById('speedtest-btn');
    const speedtestResult = document.getElementById('speedtest-result');

    const elSsid = document.getElementById('m-ssid');
    const elPhy = document.getElementById('m-phy');
    const elRssi = document.getElementById('m-rssi');
    const elRssiQual = document.getElementById('m-rssi-qual');
    const elRssiFill = document.getElementById('rssi-fill');
    const elIp = document.getElementById('m-ip');
    const elGw = document.getElementById('m-gw');
    const elMac = document.getElementById('m-mac');
    const elBssid = document.getElementById('m-bssid');
    const elRtt = document.getElementById('m-rtt');
    const elUptime = document.getElementById('m-uptime');
    const elHeap = document.getElementById('m-heap');

    const state = {
      mode: 'pulse',
      maxBrightness: 40,
      fadePeriodMs: 2400,
      isDragging: false,
      debounceTimer: null
    };

    function syncSliderVisual(slider) {
      slider.style.setProperty('--attr-min', slider.min || '0');
      slider.style.setProperty('--attr-max', slider.max || '100');
      slider.style.setProperty('--control-value', slider.value);
    }

    function speedValueToPeriodMs(sliderVal) {
      return 5400 - Number(sliderVal);
    }

    function periodMsToSpeedValue(periodMs) {
      return Math.min(5000, Math.max(400, 5400 - Number(periodMs)));
    }

    function updateControlLabels() {
      const pct = Number(brightnessSlider.value);
      const maxPwm = Math.round((255 * pct) / 100);
      brightnessLabel.textContent = `${pct} % (max. PWM ${maxPwm}/255)`;
      brightnessSlider.setAttribute('aria-valuetext', `${pct} Prozent`);

      const periodMs = speedValueToPeriodMs(speedSlider.value);
      const sec = (periodMs / 1000).toFixed(2).replace('.', ',');
      const hz = (1000 / periodMs).toFixed(2).replace('.', ',');
      speedLabel.textContent = `${sec} s / Zyklus (${hz} Hz)`;
      speedSlider.setAttribute('aria-valuetext', `${sec} Sekunden pro Zyklus`);

      modeButtons.forEach((btn) => {
        btn.setAttribute('aria-pressed', String(btn.dataset.mode === state.mode));
      });

      speedSlider.disabled = state.mode !== 'pulse';
      brightnessSlider.disabled = state.mode === 'off';
    }

    function rssiToPercent(rssi) {
      if (rssi <= -100) return 0;
      if (rssi >= -50) return 100;
      return Math.round(2 * (rssi + 100));
    }

    function rssiQualityLabel(rssi) {
      if (rssi >= -55) return 'Ausgezeichnet';
      if (rssi >= -67) return 'Sehr gut';
      if (rssi >= -75) return 'Gut';
      if (rssi >= -85) return 'Mittel';
      return 'Schwach';
    }

    function formatUptime(sec) {
      const h = Math.floor(sec / 3600);
      const m = Math.floor((sec % 3600) / 60);
      const s = sec % 60;
      if (h > 0) return `${h}h ${m}m ${s}s`;
      if (m > 0) return `${m}m ${s}s`;
      return `${s}s`;
    }

    function renderStatus(data, rttMs) {
      connBadge.dataset.online = data.connected ? 'true' : 'false';
      connText.textContent = data.connected ? 'Verbunden' : 'Getrennt';

      if (!state.isDragging) {
        state.mode = data.mode || 'pulse';
        state.maxBrightness = Number(data.maxBrightness ?? 40);
        state.fadePeriodMs = Number(data.fadePeriodMs ?? 2400);
        brightnessSlider.value = String(state.maxBrightness);
        speedSlider.value = String(periodMsToSpeedValue(state.fadePeriodMs));
        syncSliderVisual(brightnessSlider);
        syncSliderVisual(speedSlider);
        updateControlLabels();
      }

      ledReadout.textContent = `PWM: ${data.dutyPercent ?? 0} % (${data.duty ?? 0}/255)`;
      elSsid.textContent = data.ssid || '--';
      elPhy.textContent = `${data.phyMode || '802.11'} · Kanal ${data.channel ?? '--'} (${data.bandwidth || '20 MHz'})`;

      const rssi = Number(data.rssi ?? -100);
      const qualPct = rssiToPercent(rssi);
      elRssi.textContent = `${rssi} dBm (${qualPct} %)`;
      elRssiQual.textContent = `Qualität: ${rssiQualityLabel(rssi)}`;
      elRssiFill.style.width = `${qualPct}%`;

      elIp.textContent = data.ip || '--';
      elGw.textContent = `Gateway: ${data.gateway || '--'}`;
      elMac.textContent = data.mac || '--';
      elBssid.textContent = `BSSID: ${data.bssid || '--'}`;
      elRtt.textContent = `${Math.round(rttMs)} ms`;
      elUptime.textContent = `Laufzeit: ${formatUptime(Number(data.uptimeSec ?? 0))}`;
      elHeap.textContent = `${Math.round(Number(data.freeHeap ?? 0) / 1024)} KB`;
    }

    async function pushConfig() {
      const body = new URLSearchParams({
        maxBrightness: String(brightnessSlider.value),
        fadePeriodMs: String(speedValueToPeriodMs(speedSlider.value)),
        mode: state.mode
      });

      try {
        const t0 = performance.now();
        const res = await fetch('/api/config', {
          method: 'POST',
          headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
          body: body.toString()
        });
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        const data = await res.json();
        syncNote.textContent = 'Gesendet – aktiv im ESP32-RAM.';
        renderStatus(data, performance.now() - t0);
      } catch (err) {
        syncNote.textContent = 'Verbindung zum ESP32 fehlgeschlagen.';
        connBadge.dataset.online = 'false';
        connText.textContent = 'Offline';
      }
    }

    function scheduleConfigPush() {
      clearTimeout(state.debounceTimer);
      state.debounceTimer = setTimeout(pushConfig, 80);
    }

    async function pollStatus() {
      try {
        const t0 = performance.now();
        const res = await fetch('/api/status', { cache: 'no-store' });
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        const data = await res.json();
        renderStatus(data, performance.now() - t0);
      } catch (err) {
        connBadge.dataset.online = 'false';
        connText.textContent = 'Offline';
      }
    }

    async function runSpeedtest() {
      speedtestBtn.disabled = true;
      speedtestResult.textContent = 'Messung läuft (128 KB)...';
      try {
        const t0 = performance.now();
        const res = await fetch('/api/speedtest', { cache: 'no-store' });
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        const buf = await res.arrayBuffer();
        const elapsedMs = Math.max(1, performance.now() - t0);
        const bytes = buf.byteLength;
        const mbps = ((bytes * 8) / (elapsedMs / 1000)) / 1000000;
        const kbps = (bytes / 1024) / (elapsedMs / 1000);
        speedtestResult.textContent = `${mbps.toFixed(2).replace('.', ',')} Mbit/s (${Math.round(kbps)} KB/s · ${Math.round(elapsedMs)} ms)`;
      } catch (err) {
        speedtestResult.textContent = 'Messung fehlgeschlagen';
      } finally {
        speedtestBtn.disabled = false;
      }
    }

    function animateLedPreview(now) {
      let level = 0;
      const maxLevel = Number(brightnessSlider.value) / 100;
      if (state.mode === 'solid') {
        level = maxLevel;
      } else if (state.mode === 'pulse') {
        const period = speedValueToPeriodMs(speedSlider.value);
        const phase = (now % period) / period;
        const wave = 0.5 * (1 - Math.cos(Math.PI * 2 * phase));
        level = wave * wave * maxLevel;
      }
      const alpha = Math.min(1, Math.max(0.06, level));
      ledOrb.style.backgroundColor = level <= 0.005 ? '#1e293b' : `rgba(56, 189, 248, ${alpha.toFixed(3)})`;
      ledOrb.style.boxShadow = level <= 0.005 ? 'none' : `0 0 ${Math.round(18 * level)}px rgba(56, 189, 248, ${(0.85 * level).toFixed(3)})`;
      requestAnimationFrame(animateLedPreview);
    }

    [brightnessSlider, speedSlider].forEach((slider) => {
      syncSliderVisual(slider);
      slider.addEventListener('pointerdown', () => { state.isDragging = true; });
      slider.addEventListener('pointerup', () => { state.isDragging = false; });
      slider.addEventListener('pointercancel', () => { state.isDragging = false; });
      slider.addEventListener('input', () => {
        state.maxBrightness = Number(brightnessSlider.value);
        state.fadePeriodMs = speedValueToPeriodMs(speedSlider.value);
        syncSliderVisual(slider);
        updateControlLabels();
        scheduleConfigPush();
      });
      slider.addEventListener('change', () => {
        state.isDragging = false;
        clearTimeout(state.debounceTimer);
        pushConfig();
      });
    });

    modeButtons.forEach((btn) => {
      btn.addEventListener('click', () => {
        state.mode = btn.dataset.mode;
        updateControlLabels();
        pushConfig();
      });
    });

    speedtestBtn.addEventListener('click', runSpeedtest);

    updateControlLabels();
    pollStatus();
    setInterval(pollStatus, 2000);
    requestAnimationFrame(animateLedPreview);
  </script>
</body>
</html>)rawliteral";
