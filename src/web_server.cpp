#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

static const char* AP_SSID = "TankDrive";
static const char* AP_PASS = "";

// Shared command state — deliberately global (Phase 1 teaching point)
float target_v = 0.0f;
float target_w = 0.0f;

static WebServer       http(80);
static WebSocketsServer ws(81);

// ---------------------------------------------------------------------------
// Inline web UI — served from PROGMEM so no filesystem is needed in Phase 1
// ---------------------------------------------------------------------------

static const char INDEX_HTML[] PROGMEM = R"html(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
  <title>Tank Drive</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      height: 100vh;
      background: #111;
      color: #eee;
      font-family: monospace;
      gap: 14px;
    }
    canvas { touch-action: none; cursor: grab; }
    #status { font-size: 14px; }
    #vals   { font-size: 13px; color: #888; }
  </style>
</head>
<body>
  <canvas id="joystick" width="260" height="260"></canvas>
  <div id="status">connecting…</div>
  <div id="vals">v: 0.000  w: 0.000</div>
  <script src="/app.js"></script>
</body>
</html>
)html";

static const char APP_JS[] PROGMEM = R"js(
const statusEl = document.getElementById('status');
const valsEl   = document.getElementById('vals');
const canvas   = document.getElementById('joystick');
const ctx      = canvas.getContext('2d');

const R  = canvas.width / 2;
const HR = R * 0.32;
const MR = R - HR - 10;

let v = 0, w = 0;
let dragging = false;
let hx = 0, hy = 0;

function draw() {
  ctx.clearRect(0, 0, canvas.width, canvas.height);

  ctx.beginPath();
  ctx.arc(R, R, R - 4, 0, Math.PI * 2);
  ctx.fillStyle = '#1a1a1a';
  ctx.fill();
  ctx.strokeStyle = '#333';
  ctx.lineWidth = 2;
  ctx.stroke();

  ctx.strokeStyle = '#2a2a2a';
  ctx.lineWidth = 1;
  ctx.beginPath(); ctx.moveTo(R, 6); ctx.lineTo(R, canvas.height - 6); ctx.stroke();
  ctx.beginPath(); ctx.moveTo(6, R); ctx.lineTo(canvas.width - 6, R);  ctx.stroke();

  ctx.beginPath();
  ctx.arc(R + hx, R + hy, HR, 0, Math.PI * 2);
  ctx.fillStyle = dragging ? '#0cf' : '#08a';
  ctx.fill();
}

function setHandle(ex, ey) {
  const rect = canvas.getBoundingClientRect();
  let dx = (ex - rect.left)  - R;
  let dy = (ey - rect.top)   - R;
  const dist = Math.hypot(dx, dy);
  if (dist > MR) { dx = dx / dist * MR; dy = dy / dist * MR; }
  hx = dx; hy = dy;
  w  =  dx / MR;
  v  = -dy / MR;
  draw();
  valsEl.textContent = 'v: ' + v.toFixed(3) + '  w: ' + w.toFixed(3);
}

function resetHandle() {
  hx = 0; hy = 0; v = 0; w = 0;
  draw();
  valsEl.textContent = 'v: 0.000  w: 0.000';
}

canvas.addEventListener('mousedown',  e => { dragging = true;  setHandle(e.clientX, e.clientY); });
canvas.addEventListener('mousemove',  e => { if (dragging) setHandle(e.clientX, e.clientY); });
canvas.addEventListener('mouseup',    ()  => { dragging = false; resetHandle(); });
canvas.addEventListener('mouseleave', ()  => { if (dragging) { dragging = false; resetHandle(); } });

canvas.addEventListener('touchstart', e => { e.preventDefault(); dragging = true;  setHandle(e.touches[0].clientX, e.touches[0].clientY); }, { passive: false });
canvas.addEventListener('touchmove',  e => { e.preventDefault(); if (dragging) setHandle(e.touches[0].clientX, e.touches[0].clientY); }, { passive: false });
canvas.addEventListener('touchend',   e => { e.preventDefault(); dragging = false; resetHandle(); }, { passive: false });

draw();

const ws = new WebSocket('ws://' + location.hostname + ':81');

ws.onopen  = () => { statusEl.textContent = 'connected';    statusEl.style.color = '#0f0'; };
ws.onclose = () => { statusEl.textContent = 'disconnected'; statusEl.style.color = '#f44'; resetHandle(); };
ws.onerror = () => { statusEl.textContent = 'error';        statusEl.style.color = '#f44'; };

setInterval(() => {
  if (ws.readyState === WebSocket.OPEN) {
    ws.send('{"v":' + v.toFixed(3) + ',"w":' + w.toFixed(3) + '}');
  }
}, 33);
)js";

// ---------------------------------------------------------------------------

static void onWsEvent(uint8_t client, WStype_t type, uint8_t* payload, size_t length) {
    if (type != WStype_TEXT) return;

    float v = 0.0f, w = 0.0f;
    if (sscanf((char*)payload, "{\"v\":%f,\"w\":%f}", &v, &w) == 2) {
        target_v = constrain(v, -1.0f, 1.0f);
        target_w = constrain(w, -1.0f, 1.0f);
    }
}

void WebServer_init() {
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.printf("[WiFi] AP ready — SSID: %s  IP: %s\n",
                  AP_SSID, WiFi.softAPIP().toString().c_str());

    http.on("/", []() {
        http.send_P(200, "text/html", INDEX_HTML);
    });
    http.on("/app.js", []() {
        http.send_P(200, "application/javascript", APP_JS);
    });
    http.begin();

    ws.begin();
    ws.onEvent(onWsEvent);

    Serial.println("[WebServer] HTTP :80  WS :81");
}

void WebServer_tick() {
    http.handleClient();
    ws.loop();
}
