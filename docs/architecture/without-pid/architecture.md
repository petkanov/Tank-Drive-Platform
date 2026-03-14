# Tank Drive Platform Architecture (Open‑Loop Version)

## Overview

This document describes the control architecture for a proof‑of‑concept tracked robot built with an **ESP32**, two **brushed DC motors**, and external **H‑bridge motor drivers**.

The robot uses a **differential‑drive tracked chassis**, meaning motion is produced by independently controlling the left and right tracks.

The current hardware **does not include wheel or shaft encoders**. As a result, the drivetrain operates in **open‑loop mode**. Motor commands represent **requested effort (PWM)** rather than guaranteed physical speed.

The goal of this architecture is to provide:

- clean layering
- deterministic actuation timing
- smooth and controllable manual driving
- robust safety behavior
- a clear upgrade path to encoder‑based closed‑loop control

This design intentionally separates **motion intent** from **motor actuation** so future feedback control can be added without redesigning the system.

---

# 1. Differential Drive Motion Model

The robot is controlled using **motion intent variables**:

- `v` — linear motion intent (forward/backward)
- `w` — angular motion intent (turning)

Both are normalized values in the range:

```
[-1.0 , +1.0]
```

These are converted into left/right drive commands using the differential mixing equations:

```
left_cmd  = v - w
right_cmd = v + w
```

This produces the full motion space:

| v | w | Behavior |
|---|---|---|
| >0 | 0 | drive forward |
| <0 | 0 | drive backward |
| 0 | >0 | rotate right |
| 0 | <0 | rotate left |
| ≠0 | ≠0 | curved motion |

Because the robot has no encoders, these values represent **motor effort commands**, not guaranteed speeds.

---

# 2. Open‑Loop Motion Control

Without encoders the firmware **cannot measure**:

- real motor RPM
- track velocity
- slip or drivetrain imbalance

Therefore the system sends **PWM effort commands** to the motors and relies on mechanical consistency.

Consequences of open‑loop operation:

- equal PWM does not guarantee equal track speed
- the robot may drift while driving straight
- turning radius varies with load
- battery voltage affects behavior
- floor surface affects behavior

The architecture explicitly acknowledges these limitations.

Closed‑loop speed control using encoders may be added later.

---

# 3. Motion Intent Abstraction

The system deliberately avoids exposing raw motor control to the UI.

All external control sources provide only:

```
(v, w)
```

The firmware is responsible for:

- interpreting motion intent
- shaping commands
- applying safety rules
- converting commands to PWM

This prevents control logic from leaking into the UI.

---

# 4. System Layering

The architecture is implemented as a layered pipeline:

1. **Input layer** — joystick or UI input
2. **Transport layer** — WebSocket communication
3. **Shared command state** — latest motion intent
4. **Control loop** — deterministic execution
5. **Mixer** — differential drive conversion
6. **Motion conditioning** — shaping and smoothing
7. **Motor driver layer** — hardware control
8. **Safety system** — watchdog and emergency stop

Each layer has a single responsibility.

---

# 5. Web‑Based Virtual Joystick

The robot is controlled through a **web UI served by the ESP32**.

The interface uses a **virtual joystick** instead of directional buttons.

Joystick axes map directly to motion intent:

```
vertical axis   → v
horizontal axis → w
```

Features:

- mobile‑friendly UI
- continuous command streaming
- connection status indicator
- emergency stop button
- joystick reset on disconnect

---

# 6. Communication Model

Communication uses **WebSocket over Wi‑Fi**.

Advantages:

- persistent connection
- low latency
- bidirectional communication

The UI streams control packets at approximately:

```
30–50 Hz
```

These packets act as both:

- motion commands
- heartbeat for safety timeout detection

---

# 7. Shared Motion Command State

Network callbacks **do not directly control motors**.

Instead they update the latest command structure:

```cpp
struct MotionCommand {
    float v;
    float w;
    uint32_t timestamp;
};
```

Only the **most recent command** is stored.

Older commands are discarded.

---

# 8. Periodic Control Loop

Motor outputs are updated only inside a fixed‑rate control loop.

Typical loop period:

```
10–20 ms (50–100 Hz)
```

Execution pipeline:

1. check safety state
2. check command timeout
3. read latest command
4. apply deadband
5. apply expo shaping
6. apply speed‑based turn attenuation
7. perform differential mixing
8. convert to center/diff representation
9. apply center slew limiting
10. apply diff slew limiting
11. reconstruct left/right commands
12. apply minimum effective PWM mapping
13. convert to PWM and direction
14. update motor drivers

The control loop ensures deterministic actuation timing independent of network packet arrival.

---

# 9. Differential Mixing

The mixer converts motion intent to motor effort commands:

```
left_cmd  = v - w
right_cmd = v + w
```

Commands are normalized to remain within:

```
[-1.0 , +1.0]
```

---

# 10. Motion Conditioning

The motion conditioning layer stabilizes commands before they reach the motors.

Because the system is open‑loop, conditioning is critical to avoid twitchy or unstable behavior.

Pipeline:

```
(v,w)
 ↓
Deadband
 ↓
Expo shaping
 ↓
Turn attenuation
 ↓
Differential mixing
 ↓
Center/Diff decomposition
 ↓
Center slew limit
 ↓
Diff slew limit
 ↓
Left/right reconstruction
 ↓
Minimum PWM mapping
```

### Deadband

Removes tiny joystick noise:

```
if |x| < threshold → x = 0
```

### Expo Input Shaping

Improves low‑speed controllability:

```
y = (1 - e)x + e x^3
```

### Turn Attenuation

Reduces turn aggressiveness at higher speeds:

```
w = w * (1 - abs(v))
```

### Center / Differential Decomposition

Separate forward motion from turning:

```
c = (left_cmd + right_cmd) / 2
d = (right_cmd - left_cmd) / 2
```

Where:

```
c = forward thrust
d = turning intensity
```

### Slew Limiting

Limits how quickly commands change.

Two independent limits are used:

- **center limit** — acceleration/deceleration
- **diff limit** — turn buildup

### Command Reconstruction

```
left_cmd  = c - d
right_cmd = c + d
```

### Minimum Effective PWM

Small PWM values often fail to move a motor.

Commands above deadband are remapped to a minimum usable level.

Example parameters:

```
min_pwm_left
min_pwm_right
```

---

# 11. Motor Driver Layer

The driver layer converts normalized commands into hardware signals.

```
sign      → motor direction
magnitude → PWM duty cycle
```

Example:

```
left_cmd = -0.6
→ reverse
→ 60% PWM
```

---

# 12. Safety System

Safety overrides all motion commands.

The robot stops when:

- commands stop arriving
- connection is lost
- emergency stop is triggered
- system startup is incomplete

### Command Timeout

If no command arrives within the allowed window:

```
motors stop immediately
```

### Emergency Stop

Emergency stop **latches** until cleared.

### Startup Safety

Motors remain disabled until valid control communication begins.

---

# 13. Wi‑Fi Reliability

The system must tolerate unstable Wi‑Fi.

UI responsibilities:

- detect connection state
- attempt reconnect
- reset joystick on disconnect

ESP32 responsibilities:

- accept reconnecting clients
- rely on command timeout watchdog

---

# 14. Command Streaming Rate

Commands are transmitted at:

```
30–50 Hz
```

Even if joystick position is unchanged.

This maintains the safety heartbeat.

---

# 15. Testing Philosophy

Testing focuses on **behavioral consistency**, not speed accuracy.

Tests include:

- forward motion
- reverse motion
- turning while moving
- pivot turns
- ramp smoothness
- trim calibration
- watchdog timeout
- emergency stop behavior

---

# 16. Future Closed‑Loop Control

Encoders may be added in future versions.

This would allow:

- speed measurement
- error calculation
- PID regulation

The current architecture was designed so this upgrade can be integrated without rewriting the system.

---

# 17. Alternative Control Interfaces

Future inputs may include:

- physical joystick
- Bluetooth controller
- gamepad
- autonomous navigation

All must generate the same motion intent:

```
(v, w)
```

---

# 18. Runtime Ownership Model

| Component | Responsibility |
|---|---|
| UI | joystick input |
| Transport | message reception |
| Command State | latest desired motion |
| Control Loop | actuation timing |
| Mixer | differential drive conversion |
| Conditioning | smoothing and shaping |
| Motor Layer | hardware signals |
| Safety | stop authority |

---

# 19. Operational Flow

Normal operation:

1. user moves joystick
2. UI computes `(v,w)`
3. commands stream via WebSocket
4. ESP32 updates shared state
5. control loop executes
6. safety checks run
7. motion conditioning pipeline runs
8. PWM commands applied
9. robot moves

If commands stop arriving:

```
watchdog triggers → motors stop
```

---

# 20. Architectural Goals

The architecture prioritizes:

- simplicity
- determinism
- safety
- extensibility

while avoiding anti‑patterns such as:

- UI controlling PWM directly
- motor updates inside network callbacks
- missing safety timeouts
- mixed control responsibilities

---

## Note About Backlog

The backlog and implementation roadmap currently follow this document but should be moved into a **separate `backlog.md` file** in the future to keep this architecture document focused purely on system design.