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
  v  = -dy / MR;   // canvas Y is inverted: up = forward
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

// Connect to the ESP32 WebSocket server on port 81
const ws = new WebSocket('ws://' + location.hostname + ':81');

ws.onopen  = () => { statusEl.textContent = 'connected';    statusEl.style.color = '#0f0'; };
ws.onclose = () => { statusEl.textContent = 'disconnected'; statusEl.style.color = '#f44'; resetHandle(); };
ws.onerror = () => { statusEl.textContent = 'error';        statusEl.style.color = '#f44'; };

// Stream commands at ~30 Hz
setInterval(() => {
  if (ws.readyState === WebSocket.OPEN) {
    ws.send('{"v":' + v.toFixed(3) + ',"w":' + w.toFixed(3) + '}');
  }
}, 33);
