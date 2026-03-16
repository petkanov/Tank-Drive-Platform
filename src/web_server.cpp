#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>

static const char* WIFI_SSID = "TP-Link_F883";
static const char* WIFI_PASS = "nyD8ZSx3";
static const char* MDNS_NAME = "tank";

// Shared command state — deliberately global (Phase 1 teaching point)
float target_v = 0.0f;
float target_w = 0.0f;

static AsyncWebServer server(80);
static AsyncWebSocket ws("/ws");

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

  <div style="margin-top:12px;font-size:12px;color:#777;text-align:center">
    <div>LAN IP: <span id="apip">-</span></div>
    <div>mDNS: <span id="mdns">-</span></div>
  </div>

  <script src="/app.js"></script>
</body>
</html>
)html";

static const char APP_JS[] PROGMEM = R"js(
const statusEl = document.getElementById('status');
const valsEl   = document.getElementById('vals');
const apipEl   = document.getElementById('apip');
const mdnsEl   = document.getElementById('mdns');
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

// WebSocket on the same host, path /ws
const ws = new WebSocket('ws://' + location.hostname + '/ws');

ws.onopen  = () => { statusEl.textContent = 'connected';    statusEl.style.color = '#0f0'; };
ws.onclose = () => { statusEl.textContent = 'disconnected'; statusEl.style.color = '#f44'; resetHandle(); };
ws.onerror = () => { statusEl.textContent = 'error';        statusEl.style.color = '#f44'; };

// Stream commands at ~30 Hz
setInterval(() => {
  if (ws.readyState === WebSocket.OPEN) {
    ws.send('{"v":' + v.toFixed(3) + ',"w":' + w.toFixed(3) + '}');
  }
}, 33);

// Fetch network information
fetch('/info')
  .then(r => r.json())
  .then(d => {
    if (apipEl) apipEl.textContent = d.ap_ip;
    if (mdnsEl) mdnsEl.textContent = d.mdns;
  })
  .catch(() => {});
)js";

// ---------------------------------------------------------------------------

static void onWsEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
                      AwsEventType type, void* arg, uint8_t* data, size_t len) {
    if (type != WS_EVT_DATA) return;

    AwsFrameInfo* info = (AwsFrameInfo*)arg;
    if (!info->final || info->index != 0 || info->len != len) return;  // single-frame only
    if (info->opcode != WS_TEXT) return;

    char buf[64];
    size_t copyLen = min(len, sizeof(buf) - 1);
    memcpy(buf, data, copyLen);
    buf[copyLen] = '\0';

    float v = 0.0f, w = 0.0f;
    if (sscanf(buf, "{\"v\":%f,\"w\":%f}", &v, &w) == 2) {
        target_v = constrain(v, -1.0f, 1.0f);
        target_w = constrain(w, -1.0f, 1.0f);
    }
}

void WebServer_init() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.printf("[WiFi] Connected. IP: %s\n", WiFi.localIP().toString().c_str());

    if (MDNS.begin(MDNS_NAME)) {
        Serial.printf("[mDNS] Hostname: http://%s.local\n", MDNS_NAME);
    } else {
        Serial.println("[mDNS] Failed to start");
    }

    ws.onEvent(onWsEvent);
    server.addHandler(&ws);

    server.on("/", HTTP_GET, [](AsyncWebServerRequest* request) {
        request->send_P(200, "text/html", INDEX_HTML);
    });
    server.on("/app.js", HTTP_GET, [](AsyncWebServerRequest* request) {
        request->send_P(200, "application/javascript", APP_JS);
    });
    server.on("/info", HTTP_GET, [](AsyncWebServerRequest* request) {
        String json = "{\"ap_ip\":\"" + WiFi.localIP().toString() +
                      "\",\"mdns\":\"http://" + String(MDNS_NAME) + ".local\"}";
        request->send(200, "application/json", json);
    });

    server.begin();
    Serial.println("[WebServer] HTTP :80  WS :80/ws");
}

void WebServer_tick() {
    // Async server needs no polling. Called from loop() only to free
    // memory from disconnected WebSocket clients.
    ws.cleanupClients();
}
