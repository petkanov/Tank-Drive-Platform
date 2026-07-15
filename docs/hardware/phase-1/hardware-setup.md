# Phase 1 — Hardware Setup

This document describes the **minimal hardware configuration used in Phase 1** of the tracked robot project.

The goal of Phase 1 is not to build the final robotics platform but to create the **simplest possible hardware system that allows the robot to move under browser control**.

At this stage the system intentionally avoids more advanced components such as encoders or sensors so that students can focus on the **basic control pipeline**:

Browser UI → Wi‑Fi → ESP32 → Motor Driver → Motors

---

# 1. Phase 1 Hardware Overview

The Phase 1 reference platform contains only the components required to demonstrate remote control of the robot.

Core components:

- ESP32 microcontroller
- Two **IBT‑2 (BTS7960) high‑current motor driver modules**
- Two DC gear motors
- Battery power source
- Tracked robot chassis

The robot operates entirely in **open‑loop mode**, meaning the controller sends motor commands but does not measure the resulting motion.

---

# 2. Microcontroller

Controller: **ESP32**

Responsibilities in Phase 1:

- connecting to the local Wi‑Fi network
- hosting the browser-based control interface
- maintaining the WebSocket command channel
- converting motion commands `(v, w)` into motor signals
- generating PWM signals for motor speed

Important characteristics:

- dual-core microcontroller
- hardware PWM generator (LEDC)
- integrated Wi‑Fi
- sufficient performance for control loops in the tens of Hz

In this phase the ESP32 acts primarily as a **network-controlled motor controller**.

---

# 3. Drive System

Drive configuration: **Differential tracked drive**

The robot moves by controlling the **left and right tracks independently**.

Examples:

- both tracks forward → straight movement
- both tracks backward → reverse movement
- tracks opposite directions → rotation in place
- tracks different speeds → curved motion

This drive model is the reason the control software operates on the motion parameters:

```
(v, w)
```

Where:

- `v` = forward/backward velocity command
- `w` = turning command

These are later converted into **left and right motor commands**.

---

# 4. Motors

Motor type: **Brushed DC gear motors**

Properties:

- speed controlled using PWM
- direction controlled through the H‑bridge
- no encoder feedback

Because the motors do **not include encoders**, the Phase 1 system uses **open‑loop effort control**.

This means:

- the controller cannot measure actual wheel speed
- straight driving may drift
- motor behavior varies with load and battery voltage

These limitations are intentional and will later motivate the introduction of closed‑loop control.

---

# 5. Motor Driver

Motor driver: **IBT‑2 (BTS7960) high‑current motor driver module**

```
                 +-----------------------------+
                 |        IBT-2 Driver         |
                 |        (BTS7960)            |
                 |                             |   ESP32   
                 |  RPWM  ◀──────── LEFT_RPWM  |  GPIO32    
                 |  LPWM  ◀──────── LEFT_LPWM  |  GPIO33
                 |                             |
                 |  R_EN  ◀──────── 5V         |
                 |  L_EN  ◀──────── 5V         |
                 |  VCC   ◀──────── 5V         |
                 |  GND   ◀──────── GND        |
                 |                             |
Battery +  ─────▶|  B+                         |
Battery -  ─────▶|  B-                         |
                 |                             |
                 |  M+  ─────────▶  Motor +    |
                 |  M-  ─────────▶  Motor -    |
                 +-----------------------------+
```
### Current Sensing Pins
``` 
R_IS 
L_IS 
```
These outputs provide current sensing information. They output an analog voltage proportional to the motor current. 

Possible uses:
- current monitoring
- motor stall detection
- overload protection

---

### Enable Pins (`R_EN`, `L_EN`)

The IBT-2 driver includes two enable pins:

- `R_EN` (Right half-bridge enable)
- `L_EN` (Left half-bridge enable)

These pins control whether the internal half-bridges are active.

Behavior:

- HIGH → corresponding half-bridge is enabled
- LOW  → corresponding half-bridge is disabled (no motor drive)

In Phase 1, both pins are **tied directly to 5V**, meaning:

- the driver is always enabled
- control is handled entirely through the PWM signals (`RPWM`, `LPWM`)

Why this is done in Phase 1:

- simplifies wiring
- avoids additional GPIO usage
- keeps focus on core control concepts

In later phases, these pins can be connected to ESP32 GPIOs to allow:

- emergency stop (cut motor power instantly)
- fault handling
- safer system startup behavior

---

The Phase 1 platform uses the **IBT‑2 motor driver**, which is based on the BTS7960 half‑bridge driver chips.

Each IBT‑2 board contains **two BTS7960 half‑bridges**, which together form a full H‑bridge capable of driving a DC motor in both directions.

Responsibilities of the motor driver:

- convert low‑power ESP32 control signals into high‑current motor drive signals
- control motor direction
- control motor speed using PWM

The motor driver sits between the **ESP32 control logic** and the **physical motors**.

Conceptual chain:

```
ESP32
  ↓
IBT‑2 Motor Driver
  ↓
DC Motor
```

Because the motors draw significantly more current than the ESP32 can provide, the driver module is responsible for switching the motor power safely.

---

# 6. Motor Control Signals

The IBT‑2 driver uses a **dual‑PWM control model** instead of the more common DIR + PWM configuration.

Each motor driver receives two PWM control signals from the ESP32:

Left motor driver:

- `LEFT_RPWM`
- `LEFT_LPWM`

Right motor driver:

- `RIGHT_RPWM`
- `RIGHT_LPWM`

Conceptually this wiring looks like:

```
ESP32                    IBT‑2 Motor Driver

LEFT_RPWM        ─────▶  RPWM
LEFT_LPWM        ─────▶  LPWM

RIGHT_RPWM       ─────▶  RPWM
RIGHT_LPWM       ─────▶  LPWM
```

Motor direction is determined by **which PWM signal is active**.

Forward motion:

```
RPWM = PWM signal
LPWM = 0
```

Reverse motion:

```
RPWM = 0
LPWM = PWM signal
```

Motor stop:

```
RPWM = 0
LPWM = 0
```

This means the firmware must ensure that **only one PWM channel is active at a time**.

The PWM duty cycle controls the motor speed.

---

# 6.1 Example ESP32 Pin Mapping

In Phase 1 the firmware uses specific ESP32 GPIO pins to drive the IBT‑2 motor drivers.

Example reference mapping used in the project:

```
ESP32 GPIO              IBT‑2 Driver Signal

GPIO32   ───────────▶   LEFT_RPWM
GPIO33   ───────────▶   LEFT_LPWM

GPIO25   ───────────▶   RIGHT_RPWM
GPIO26   ───────────▶   RIGHT_LPWM
```

# 6.2 Phase 1 Wiring Overview

The following simplified wiring diagram shows how the **ESP32**, the **IBT‑2 motor drivers**, and the **DC motors** are connected in Phase 1.

This diagram intentionally shows only the **essential control signals** required to make the robot move.

```
             ESP32

        GPIO32 ─────────▶ LEFT_RPWM
        GPIO33 ─────────▶ LEFT_LPWM
                          │
                          │
                     IBT‑2 Driver (Left)
                          │
                          │
                     Left DC Motor


        GPIO25 ─────────▶ RIGHT_RPWM
        GPIO26 ─────────▶ RIGHT_LPWM
                          │
                          │
                     IBT‑2 Driver (Right)
                          │
                          │
                     Right DC Motor


        5V  ────────────▶ R_EN
        5V  ────────────▶ L_EN

        GND ────────────▶ GND
```

Power wiring (simplified):

```
Battery +  ─────────▶  B+  (IBT‑2)
Battery −  ─────────▶  B−  (IBT‑2)

IBT‑2 M+ / M−  ─────▶  Motor terminals
```

Notes:

- Each motor uses **one IBT‑2 driver board**.
- The ESP32 provides only **control signals**, not motor power.
- The battery supplies the **high current required by the motors**.
- The ESP32 ground **must be shared** with the motor driver ground.

This wiring layout is sufficient for the **Phase 1 goal: browser‑controlled movement of the robot**.

Later phases may add:

- encoder wiring
- current sensing
- battery monitoring
- driver enable control from firmware

These additions expand the system toward more advanced robotics capabilities.

# 7. PWM Configuration

# 7. PWM Configuration

The ESP32 uses its hardware PWM generator (LEDC) to produce the RPWM and LPWM control signals used by the IBT‑2 driver.

Phase 1 configuration:

- PWM resolution: **8 bits**
- PWM frequency: **1000 Hz**

An 8‑bit resolution provides duty values from:

```
0 → 255
```

These values map directly to the motor command magnitude.

The 1 kHz frequency is chosen because it:

- works reliably with most motor drivers
- avoids extremely slow switching
- keeps the configuration simple for early development

Later phases may increase the PWM frequency to reduce audible motor noise.

---

# 8. Power System

The robot is powered by a battery pack.

Typical configuration:

```
Battery
   │
   ├── Motor Driver (motor power)
   │
   └── Voltage Regulator → ESP32 (logic power)
```

Important considerations:

- motors draw significantly more current than the ESP32
- voltage may drop under heavy load

These factors can influence motor performance.

---

# 9. What Phase 1 Deliberately Does NOT Include

To keep the system simple for learning purposes, Phase 1 **does not include**:

- wheel encoders
- IMU sensors
- current sensors
- battery monitoring

The absence of these components keeps the focus on the **basic control pipeline** and prepares the groundwork for later phases where more advanced hardware is introduced.

---

# 10. Relationship to the Software Architecture

The Phase 1 hardware directly supports the minimal control architecture:

```
Browser UI
   ↓
WebSocket
   ↓
ESP32
   ↓
Motor Driver
   ↓
Tracks
```

At this stage the robot simply converts remote commands into motor effort.

More advanced control concepts such as motion conditioning, telemetry, calibration, and closed‑loop feedback will be introduced in later phases of the project.
