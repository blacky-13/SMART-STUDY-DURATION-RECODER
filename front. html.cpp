<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8"/>
<meta name="viewport" content="width=device-width, initial-scale=1.0"/>
<title>FocusFlow � Study Timer</title>
<link href="https://fonts.googleapis.com/css2?family=DM+Serif+Display:ital@0;1&family=DM+Mono:wght@300;400;500&family=DM+Sans:wght@300;400;500&display=swap" rel="stylesheet"/>
<style>
  *, *::before, *::after { box-sizing: border-box; margin: 0; padding: 0; }

  :root {
    --bg:        #0b0e14;
    --surface:   #111520;
    --border:    rgba(255,255,255,0.07);
    --green:     #00e5a0;
    --green-dim: rgba(0,229,160,0.12);
    --amber:     #fbbf24;
    --red:       #ff5c5c;
    --text:      #e8ecf2;
    --muted:     #5a6478;
    --ring:      rgba(0,229,160,0.25);
  }

  body {
    background: var(--bg);
    color: var(--text);
    font-family: 'DM Sans', sans-serif;
    min-height: 100vh;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    overflow: hidden;
    position: relative;
  }

  /* -- BACKGROUND -- */
  .bg-grid {
    position: fixed; inset: 0; z-index: 0;
    background-image:
      linear-gradient(rgba(255,255,255,.025) 1px, transparent 1px),
      linear-gradient(90deg, rgba(255,255,255,.025) 1px, transparent 1px);
    background-size: 48px 48px;
    mask-image: radial-gradient(ellipse 80% 80% at 50% 50%, black, transparent);
  }

  .bg-glow {
    position: fixed; inset: 0; z-index: 0;
    background:
      radial-gradient(ellipse 600px 400px at 30% 20%, rgba(0,229,160,0.04) 0%, transparent 70%),
      radial-gradient(ellipse 500px 500px at 70% 80%, rgba(99,102,241,0.06) 0%, transparent 70%);
  }

  /* -- LAYOUT -- */
  .app {
    position: relative; z-index: 2;
    width: 100%;
    max-width: 520px;
    padding: 32px 24px;
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 28px;
  }

  /* -- HEADER -- */
  .header {
    text-align: center;
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 6px;
  }

  .logo-pill {
    display: inline-flex;
    align-items: center;
    gap: 7px;
    background: var(--green-dim);
    border: 1px solid rgba(0,229,160,0.2);
    padding: 5px 14px;
    border-radius: 100px;
    font-size: 11px;
    font-weight: 500;
    letter-spacing: 1.2px;
    text-transform: uppercase;
    color: var(--green);
    margin-bottom: 6px;
  }

  .logo-dot {
    width: 6px; height: 6px;
    background: var(--green);
    border-radius: 50%;
    animation: pulse-dot 2s ease-in-out infinite;
  }

  @keyframes pulse-dot {
    0%,100% { opacity: 1; transform: scale(1); }
    50%      { opacity: 0.4; transform: scale(0.7); }
  }

  .header h1 {
    font-family: 'DM Serif Display', serif;
    font-size: 32px;
    font-weight: 400;
    letter-spacing: -0.5px;
    color: var(--text);
  }

  .header p {
    font-size: 13px;
    color: var(--muted);
    font-weight: 300;
  }

  /* -- CLOCK RING -- */
  .clock-wrap {
    position: relative;
    width: 260px;
    height: 260px;
  }

  .ring-svg {
    position: absolute;
    top: 0; left: 0;
    width: 100%; height: 100%;
    transform: rotate(-90deg);
  }

  .ring-track {
    fill: none;
    stroke: rgba(255,255,255,0.05);
    stroke-width: 3;
  }

  .ring-progress {
    fill: none;
    stroke: var(--green);
    stroke-width: 3;
    stroke-linecap: round;
    stroke-dasharray: 720;
    stroke-dashoffset: 720;
    transition: stroke-dashoffset 1s linear, stroke .4s;
    filter: drop-shadow(0 0 6px var(--green));
  }

  .clock-face {
    position: absolute;
    inset: 16px;
    background: var(--surface);
    border-radius: 50%;
    border: 1px solid var(--border);
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    gap: 4px;
    box-shadow:
      inset 0 0 40px rgba(0,0,0,0.4),
      0 0 0 1px rgba(255,255,255,0.04);
  }

  .time-display {
    font-family: 'DM Mono', monospace;
    font-size: 42px;
    font-weight: 400;
    letter-spacing: 2px;
    color: var(--text);
    transition: color .3s;
    line-height: 1;
  }

  .time-label {
    font-size: 10px;
    font-weight: 500;
    letter-spacing: 2px;
    text-transform: uppercase;
    color: var(--muted);
  }

  .clock-wrap.running .time-display { color: var(--green); }
  .clock-wrap.running .ring-progress { stroke-dashoffset: 0; }

  /* -- STATS ROW -- */
  .stats-row {
    display: grid;
    grid-template-columns: 1fr 1fr 1fr;
    gap: 10px;
    width: 100%;
  }

  .stat-box {
    background: var(--surface);
    border: 1px solid var(--border);
    border-radius: 14px;
    padding: 14px 10px;
    text-align: center;
  }

  .stat-val {
    font-family: 'DM Mono', monospace;
    font-size: 20px;
    font-weight: 500;
    color: var(--text);
  }

  .stat-key {
    font-size: 10px;
    letter-spacing: 1px;
    text-transform: uppercase;
    color: var(--muted);
    margin-top: 4px;
  }

  /* -- SUBJECT INPUT -- */
  .subject-wrap {
    width: 100%;
    position: relative;
  }

  .subject-wrap label {
    display: block;
    font-size: 11px;
    font-weight: 500;
    letter-spacing: 1px;
    text-transform: uppercase;
    color: var(--muted);
    margin-bottom: 8px;
  }

  .subject-wrap input {
    width: 100%;
    background: var(--surface);
    border: 1px solid var(--border);
    border-radius: 12px;
    padding: 12px 16px;
    color: var(--text);
    font-family: 'DM Sans', sans-serif;
    font-size: 14px;
    outline: none;
    transition: border-color .2s, box-shadow .2s;
  }

  .subject-wrap input:focus {
    border-color: rgba(0,229,160,0.35);
    box-shadow: 0 0 0 3px rgba(0,229,160,0.08);
  }

  .subject-wrap input::placeholder { color: var(--muted); }

  /* -- BUTTONS -- */
  .controls {
    display: flex;
    gap: 12px;
    width: 100%;
  }

  .btn {
    flex: 1;
    padding: 14px;
    border: none;
    border-radius: 14px;
    font-family: 'DM Sans', sans-serif;
    font-size: 14px;
    font-weight: 500;
    cursor: pointer;
    transition: transform .15s, box-shadow .15s, opacity .15s;
    letter-spacing: .3px;
  }

  .btn:active { transform: scale(0.97); }
  .btn:disabled { opacity: .35; cursor: not-allowed; }

  .btn-start {
    background: var(--green);
    color: #0b0e14;
    box-shadow: 0 4px 20px rgba(0,229,160,0.25);
  }

  .btn-start:hover:not(:disabled) {
    box-shadow: 0 6px 28px rgba(0,229,160,0.4);
    transform: translateY(-1px);
  }

  .btn-pause {
    background: var(--surface);
    border: 1px solid var(--border);
    color: var(--text);
  }

  .btn-pause:hover:not(:disabled) {
    border-color: rgba(255,255,255,0.15);
    background: #161b27;
  }

  .btn-reset {
    background: var(--surface);
    border: 1px solid var(--border);
    color: var(--muted);
    max-width: 52px;
    flex: 0 0 52px;
    font-size: 18px;
  }

  .btn-reset:hover:not(:disabled) { color: var(--red); border-color: rgba(255,92,92,0.3); }

  /* -- QUOTE -- */
  .quote-box {
    width: 100%;
    background: var(--surface);
    border: 1px solid var(--border);
    border-radius: 14px;
    padding: 16px 20px;
    display: flex;
    align-items: flex-start;
    gap: 12px;
  }

  .quote-icon {
    font-size: 20px;
    line-height: 1;
    flex-shrink: 0;
    margin-top: 2px;
    opacity: .6;
  }

  .quote-text {
    font-family: 'DM Serif Display', serif;
    font-style: italic;
    font-size: 14px;
    color: var(--muted);
    line-height: 1.55;
    transition: opacity .5s;
  }

  /* -- SESSION LOG -- */
  .log-section {
    width: 100%;
  }

  .log-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 10px;
  }

  .log-title {
    font-size: 11px;
    font-weight: 500;
    letter-spacing: 1px;
    text-transform: uppercase;
    color: var(--muted);
  }

  .log-clear {
    font-size: 11px;
    color: var(--muted);
    background: none;
    border: none;
    cursor: pointer;
    font-family: 'DM Sans', sans-serif;
    transition: color .2s;
  }

  .log-clear:hover { color: var(--red); }

  .log-list {
    display: flex;
    flex-direction: column;
    gap: 6px;
    max-height: 130px;
    overflow-y: auto;
  }

  .log-list::-webkit-scrollbar { width: 4px; }
  .log-list::-webkit-scrollbar-track { background: transparent; }
  .log-list::-webkit-scrollbar-thumb { background: var(--border); border-radius: 2px; }

  .log-item {
    background: var(--surface);
    border: 1px solid var(--border);
    border-radius: 10px;
    padding: 10px 14px;
    display: flex;
    align-items: center;
    justify-content: space-between;
    font-size: 13px;
    animation: fadeIn .3s ease;
  }

  @keyframes fadeIn {
    from { opacity: 0; transform: translateY(6px); }
    to   { opacity: 1; transform: translateY(0); }
  }

  .log-subject { font-weight: 500; }
  .log-dur { font-family: 'DM Mono', monospace; font-size: 12px; color: var(--green); }
  .log-time { font-size: 11px; color: var(--muted); }

  .log-empty {
    font-size: 13px;
    color: var(--muted);
    text-align: center;
    padding: 16px;
  }

  /* -- TOAST -- */
  .toast {
    position: fixed;
    bottom: 32px;
    left: 50%;
    transform: translateX(-50%) translateY(80px);
    background: #1c2030;
    border: 1px solid var(--border);
    border-radius: 12px;
    padding: 12px 22px;
    font-size: 13px;
    color: var(--text);
    box-shadow: 0 8px 32px rgba(0,0,0,0.4);
    transition: transform .35s cubic-bezier(.34,1.56,.64,1);
    z-index: 100;
    white-space: nowrap;
  }

  .toast.show { transform: translateX(-50%) translateY(0); }
</style>
</head>
<body>

<div class="bg-grid"></div>
<div class="bg-glow"></div>

<div class="app">

  <!-- Header -->
  <div class="header">
    <div class="logo-pill"><div class="logo-dot"></div> FocusFlow</div>
    <h1>Study Session</h1>
    <p>Track your deep work, one session at a time.</p>
  </div>

  <!-- Clock -->
  <div class="clock-wrap" id="clockWrap">
    <svg class="ring-svg" viewBox="0 0 260 260">
      <circle class="ring-track"    cx="130" cy="130" r="114.6"/>
      <circle class="ring-progress" cx="130" cy="130" r="114.6" id="ringProgress"/>
    </svg>
    <div class="clock-face">
      <div class="time-display" id="timeDisplay">00:00:00</div>
      <div class="time-label" id="timeLabel">Ready</div>
    </div>
  </div>

  <!-- Stats -->
  <div class="stats-row">
    <div class="stat-box">
      <div class="stat-val" id="statSessions">0</div>
      <div class="stat-key">Sessions</div>
    </div>
    <div class="stat-box">
      <div class="stat-val" id="statTotal">0m</div>
      <div class="stat-key">Total Today</div>
    </div>
    <div class="stat-box">
      <div class="stat-val" id="statBest">�</div>
      <div class="stat-key">Best</div>
    </div>
  </div>

  <!-- Subject -->
  <div class="subject-wrap">
    <label for="subjectInput">Subject / Task</label>
    <input id="subjectInput" type="text" placeholder="e.g. Calculus Chapter 3�" maxlength="40"/>
  </div>

  <!-- Controls -->
  <div class="controls">
    <button class="btn btn-start" id="btnStart" onclick="handleStart()">? Start</button>
    <button class="btn btn-pause" id="btnPause" onclick="handlePause()" disabled>? Pause</button>
    <button class="btn btn-reset" id="btnReset" onclick="handleReset()" title="Reset" disabled>?</button>
  </div>

  <!-- Quote -->
  <div class="quote-box">
    <span class="quote-icon">"</span>
    <div class="quote-text" id="quoteText">Loading�</div>
  </div>

  <!-- Log -->
  <div class="log-section">
    <div class="log-header">
      <span class="log-title">Session Log</span>
      <button class="log-clear" onclick="clearLog()">Clear all</button>
    </div>
    <div class="log-list" id="logList">
      <div class="log-empty">No sessions yet. Start studying! ??</div>
    </div>
  </div>

</div>

<div class="toast" id="toast"></div>

<script>
  const QUOTES = [
    "The secret of getting ahead is getting started.",
    "It always seems impossible until it's done.",
    "Focus is not about saying yes. It's about saying no.",
    "Small daily improvements lead to stunning results.",
    "You don't have to be great to start, but you have to start to be great.",
    "Deep work is the superpower of the 21st century.",
    "Discipline is choosing between what you want now and what you want most.",
    "Every expert was once a beginner.",
    "The best time to study was yesterday. The next best time is now.",
    "Success is the sum of small efforts repeated day in and day out.",
  ];

  // State
  let seconds = 0, interval = null, running = false, paused = false;
  let totalToday = 0, sessions = 0, best = 0;
  let logs = [];
  let startTime = 0; // Unix seconds when timer started

  // helper to talk to backend
  async function loadSessions() {
    try {
      const res = await fetch('/api/sessions');
      const data = await res.json();
      sessions = data.sessions;
      totalToday = data.totalToday;
      best = data.best;
      logs = data.logs;
      updateStats();
      renderLog();
    } catch (e) {
      console.error('failed to load sessions', e);
    }
  }

  async function sendSession(rec) {
    try {
      await fetch('/api/sessions', {
        method: 'POST',
        headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
        body: new URLSearchParams(rec)
      });
      await loadSessions();
    } catch (e) {
      console.error('failed to send session', e);
    }
  }

  // DOM
  const display   = document.getElementById('timeDisplay');
  const label     = document.getElementById('timeLabel');
  const wrap      = document.getElementById('clockWrap');
  const ring      = document.getElementById('ringProgress');
  const btnStart  = document.getElementById('btnStart');
  const btnPause  = document.getElementById('btnPause');
  const btnReset  = document.getElementById('btnReset');
  const subject   = document.getElementById('subjectInput');
  const quoteEl   = document.getElementById('quoteText');
  const logList   = document.getElementById('logList');

  // Ring circumference = 2p�114.6 � 720
  const CIRC = 2 * Math.PI * 114.6;
  ring.style.strokeDasharray = CIRC;
  ring.style.strokeDashoffset = CIRC;

  function fmt(s){
    const h = Math.floor(s/3600), m = Math.floor((s%3600)/60), ss = s%60;
    return [h,m,ss].map(v=>String(v).padStart(2,'0')).join(':');
  }

  function fmtMin(s) {
    const h = Math.floor(s/3600), m = Math.floor((s%3600)/60);
    return h > 0 ? ${h}h ${m}m : ${m}m;
  }

  function tick() {
    seconds++;
    display.textContent = fmt(seconds);
    // Ring: 1 full cycle = 3600s (1 hour)
    const progress = (seconds % 3600) / 3600;
    ring.style.strokeDashoffset = CIRC * (1 - progress);
  }

  function handleStart() {
    if (!running) {
      running = true; paused = false;
      startTime = Math.floor(Date.now() / 1000);
      interval = setInterval(tick, 1000);
      wrap.classList.add('running');
      label.textContent = 'Focusing�';
      btnStart.textContent = '? Running';
      btnStart.disabled = true;
      btnPause.disabled = false;
      btnReset.disabled = false;
      subject.disabled = true;
      cycleQuote();
    }
  }

  function handlePause() {
    if (running && !paused) {
      paused = true; running = false;
      clearInterval(interval);
      wrap.classList.remove('running');
      label.textContent = 'Paused';
      btnPause.textContent = '? Resume';
      btnStart.disabled = true;
    } else if (paused) {
      paused = false; running = true;
      interval = setInterval(tick, 1000);
      wrap.classList.add('running');
      label.textContent = 'Focusing�';
      btnPause.textContent = '? Pause';
    }
  }

  function handleReset() {
    if (seconds === 0) return;
    clearInterval(interval);

    // Save session
    if (seconds >= 5) {
      const subj = subject.value.trim() || 'General Study';
      const now = new Date();
      const rec = {
        subj,
        secs: seconds,
        day: now.toLocaleDateString('en-US', { weekday: 'long' }),
        date: now.getDate(),
        month: now.getMonth() + 1,
        year: now.getFullYear(),
        start: startTime,
        end: Math.floor(Date.now() / 1000)
      };
      sendSession(rec);
      showToast(`? Session saved � ${fmt(seconds)}`);
    }

    // Reset
    running = false; paused = false; seconds = 0;
    display.textContent = '00:00:00';
    label.textContent = 'Ready';
    wrap.classList.remove('running');
    ring.style.strokeDashoffset = CIRC;
    btnStart.textContent = '? Start';
    btnStart.disabled = false;
    btnPause.textContent = '? Pause';
    btnPause.disabled = true;
    btnReset.disabled = true;
    subject.disabled = false;
  }

  function updateStats() {
    document.getElementById('statSessions').textContent = sessions;
    document.getElementById('statTotal').textContent    = fmtMin(totalToday);
    document.getElementById('statBest').textContent     = best > 0 ? fmtMin(best) : '�';
  }

  function addLog(subj, secs) {
    const now = new Date();
    const timeStr = now.toLocaleTimeString([], { hour:'2-digit', minute:'2-digit' });
    logs.unshift({ subj, secs, timeStr });
    renderLog();
  }

  function renderLog() {
    if (logs.length === 0) {
      logList.innerHTML = '<div class="log-empty">No sessions yet. Start studying! ??</div>';
      return;
    }
    logList.innerHTML = logs.map(l => `
      <div class="log-item">
        <div>
          <div class="log-subject">${l.subj}</div>
          <div class="log-time">${l.timeStr}</div>
        </div>
        <div class="log-dur">${fmt(l.secs)}</div>
      </div>
    `).join('');
  }

  function clearLog() {
    logs = [];
    renderLog();
  }

  function cycleQuote() {
    const q = QUOTES[Math.floor(Math.random() * QUOTES.length)];
    quoteEl.style.opacity = 0;
    setTimeout(() => { quoteEl.textContent = q; quoteEl.style.opacity = 1; }, 300);
  }

  function showToast(msg) {
    const t = document.getElementById('toast');
    t.textContent = msg;
    t.classList.add('show');
    setTimeout(() => t.classList.remove('show'), 2800);
  }

  // Init
  cycleQuote();
  setInterval(cycleQuote, 30000);
  loadSessions();
</script>
</body>
</html>
