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
- Dual H‑bridge motor driver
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

Motor driver: **Dual H‑bridge driver module**

The motor driver acts as the power interface between the ESP32 and the motors.

The ESP32 cannot drive motors directly because motors require significantly higher current than the microcontroller can provide.

The motor driver receives low‑power logic signals from the ESP32 and switches the higher motor currents.

---

# 6. Motor Control Signals

Each motor is controlled by **three signals** from the ESP32.

Left motor signals:

- `LEFT_MOTOR_DIR_A`
- `LEFT_MOTOR_DIR_B`
- `LEFT_MOTOR_PWM`

Right motor signals:

- `RIGHT_MOTOR_DIR_A`
- `RIGHT_MOTOR_DIR_B`
- `RIGHT_MOTOR_PWM`

Conceptually this wiring looks like:

```
ESP32                    Motor Driver

LEFT_MOTOR_DIR_A   ────▶  IN1
LEFT_MOTOR_DIR_B   ────▶  IN2
LEFT_MOTOR_PWM     ────▶  PWM / EN

RIGHT_MOTOR_DIR_A  ────▶  IN1
RIGHT_MOTOR_DIR_B  ────▶  IN2
RIGHT_MOTOR_PWM    ────▶  PWM / EN
```

The two **direction pins** determine motor rotation direction.

Example logic:

```
DIR_A = HIGH
DIR_B = LOW
→ forward

DIR_A = LOW
DIR_B = HIGH
→ reverse
```

The **PWM signal** controls motor speed by varying the duty cycle.

---

# 7. PWM Configuration

The ESP32 uses its hardware PWM generator (LEDC) to produce the speed control signals.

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
