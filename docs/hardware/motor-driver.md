# Motor Driver — IBT-2 (BTS7960)

This document describes the **IBT-2 motor driver module** used by the tracked robot platform.

The IBT-2 board is based on the **BTS7960 high-current half-bridge driver** and is designed to control **high-power DC motors** from a microcontroller such as the ESP32.

The module is widely used in robotics projects because it supports:

- high current loads
- simple PWM control
- bidirectional motor control

---

# 1. Overview

The IBT-2 board internally contains **two BTS7960 half-bridge drivers**.

Together they form a **full H-bridge**, which allows the system to:

- drive the motor forward
- drive the motor in reverse
- control motor speed using PWM

Conceptual control chain:

```
ESP32
  ↓
IBT-2 Motor Driver
  ↓
DC Motor
```

---

# 2. Power and Motor Connections

The large green screw terminal is used for **motor power and motor wiring**.

Typical layout:

```
B+  → Battery positive
B-  → Battery ground
M+  → Motor terminal
M-  → Motor terminal
```

Example wiring:

```
Battery +  → B+
Battery -  → B-

Motor wire → M+
Motor wire → M-
```

Important notes:

- Motors must **never be powered directly from the ESP32**.
- The motor driver handles the high current required by the motors.

---

# 3. Logic Control Pins

The IBT-2 board exposes **eight logic pins** for microcontroller control.

These pins are typically located on the bottom header of the board.

Pin list:

```
VCC
GND
R_IS
L_IS
R_EN
L_EN
RPWM
LPWM
```

Each pin has a specific purpose described below.

---

# 4. Power Pins

## VCC

Logic supply for the control circuitry.

Typical connection:

```
ESP32 5V → VCC
```

(Some boards also work with 3.3 V logic.)

---

## GND

Common ground reference.

Connection:

```
ESP32 GND → GND
```

Important requirement:

The **ESP32 ground and motor battery ground must be connected together**.

Without a shared ground, control signals will not work correctly.

---

# 5. PWM Control Pins

The driver uses **two PWM inputs** instead of a direction + PWM model.

Pins:

```
RPWM
LPWM
```

### RPWM

Controls motor power in the **forward direction**.

### LPWM

Controls motor power in the **reverse direction**.

Only one of these signals should be active at a time.

Example logic:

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

The PWM duty cycle determines motor speed.

---

# 6. Enable Pins

Pins:

```
R_EN
L_EN
```

These pins enable the internal half-bridge drivers.

Typical usage:

```
R_EN → VCC
L_EN → VCC
```

In many projects these pins are permanently tied HIGH.

This means the driver is always enabled.

More advanced designs may connect them to GPIO pins for safety control.

---

# 7. Current Sense Pins

Pins:

```
R_IS
L_IS
```

These outputs provide **current sensing information**.

They output an analog voltage proportional to the motor current.

Possible uses:

- current monitoring
- motor stall detection
- overload protection

For the early phases of this project **these pins are not used** and can be left unconnected.

---

# 8. Wiring Example for One Motor

Example ESP32 connections:

```
ESP32 GPIO32 → RPWM
ESP32 GPIO33 → LPWM

ESP32 5V     → VCC
ESP32 GND    → GND

VCC          → R_EN
VCC          → L_EN
```

Motor power wiring:

```
Battery + → B+
Battery - → B-

Motor wires → M+ / M-
```

Conceptual diagram:

```
          Battery
             │
             │
        +-----------+
        |  IBT-2    |
        | BTS7960   |
        |           |
ESP32 RPWM ───────► RPWM
ESP32 LPWM ───────► LPWM
VCC       ───────► R_EN
VCC       ───────► L_EN
5V        ───────► VCC
GND       ───────► GND
        |           |
        |           |
        └── Motor ──┘
```

---

# 9. Using Two Drivers for a Differential Robot

A tracked robot requires **two motor drivers**.

Configuration:

```
Left motor  → IBT-2 driver #1
Right motor → IBT-2 driver #2
```

Required ESP32 pins:

```
RPWM_left
LPWM_left
RPWM_right
LPWM_right
```

Total control pins required:

```
4 GPIO pins
```

---

# 10. Differences from Simpler H-Bridge Drivers

Many H-bridge drivers use the following control model:

```
DIR_A
DIR_B
PWM
```

The IBT-2 instead uses:

```
RPWM
LPWM
```

Direction is determined by **which PWM signal is active**.

Example:

```
Forward  → RPWM active
Reverse  → LPWM active
```

This difference must be reflected in the motor driver firmware.

---

# 11. Safety Considerations

The IBT-2 driver can handle **very high currents**.

Important safety rules:

- never power motors from the ESP32
- always use a separate motor battery
- ensure proper heat dissipation
- verify wiring before applying power

Incorrect wiring can damage both the motor driver and the microcontroller.

---

# 12. Role in the System Architecture

Within the robot platform architecture, the IBT-2 driver acts as the **interface between software and the drivetrain**.

Control flow:

```
Browser UI
   ↓
ESP32 Control Software
   ↓
PWM Signals (RPWM / LPWM)
   ↓
IBT-2 Motor Driver
   ↓
Motor Torque
   ↓
Robot Motion
```


---

# 13. Wiring Diagram

The following diagram shows the typical wiring between the **ESP32**, the **IBT‑2 motor driver**, the **motor**, and the **battery power source**.

```mermaid
flowchart LR

    ESP32[ESP32 Microcontroller]
    IBT2[IBT‑2 Motor Driver\n(BTS7960)]
    MOTOR[DC Motor]
    BAT[Motor Battery]

    ESP32 -->|GPIO (RPWM)| IBT2
    ESP32 -->|GPIO (LPWM)| IBT2
    ESP32 -->|5V| IBT2
    ESP32 -->|GND| IBT2

    BAT -->|B+| IBT2
    BAT -->|B-| IBT2

    IBT2 -->|M+| MOTOR
    IBT2 -->|M-| MOTOR
```

Signal mapping summary:

```
ESP32 GPIO → RPWM
ESP32 GPIO → LPWM
ESP32 5V   → VCC
ESP32 GND  → GND

VCC        → R_EN
VCC        → L_EN

Battery +  → B+
Battery -  → B-

Motor wires → M+ / M-
```

This diagram represents **one motor driver controlling one motor**.

For a tracked robot, the system uses **two identical driver boards**:

```
Left Motor  → IBT‑2 Driver #1
Right Motor → IBT‑2 Driver #2
```

Each driver uses two ESP32 GPIO pins (RPWM and LPWM), meaning the differential drive system requires **four GPIO pins total**.
