# System Overview

This document provides a high-level conceptual overview of the entire robot control system.

The goal of this page is to give readers a **single mental model** of how the major pieces of the platform interact before diving into the detailed architecture, hardware specifications, or development phases.

Where other documents describe the system in detail, this page explains the **big picture**.

---

# 1. Conceptual System Architecture

At the highest level, the robot system consists of four major layers:

1. User Interface
2. Network Communication
3. Robot Control System
4. Physical Hardware

These layers work together to convert human input into physical motion of the robot tracks.

```
User
 │
 ▼
Browser UI (Virtual Joystick)
 │
 │ WebSocket
 ▼
ESP32 Controller
 │
 ▼
Control Loop
 │
 ▼
Motion Conditioning Pipeline
 │
 ▼
Motor Driver
 │
 ▼
Tracks
```

---

# 2. User Interface Layer

The user controls the robot through a **browser-based interface** served directly by the ESP32.

The UI contains a virtual joystick that produces two normalized motion signals:

```
v  → linear motion (forward / reverse)
w  → angular motion (turn left / right)
```

These values represent **motion intent**, not motor commands.

This abstraction is extremely important because it keeps the user interface independent from the drivetrain implementation.

Future control interfaces can generate the same `(v, w)` commands:

- physical joystick
- gamepad
- Bluetooth controller
- autonomous navigation software

All of them feed the same control pipeline.

---

# 3. Communication Layer

The browser communicates with the robot using a **WebSocket connection over Wi-Fi**.

This channel carries two primary types of messages:

### Motion Commands

```
(v, w)
```

These commands are streamed continuously from the UI to the ESP32 at a fixed rate.

The command stream serves two purposes:

1. It delivers the desired motion
2. It acts as a heartbeat proving the controller is still active

### Telemetry Messages

The robot also sends telemetry data back to the browser, allowing the UI to act as a **dashboard**.

Telemetry may include:

- control signals
- system state
- timing information

This makes the system observable rather than a black box.

---

# 4. Robot Control Layer

The ESP32 executes the robot control system.

The core of this system is a **fixed-rate control loop** that runs continuously during operation.

Typical control loop frequency:

```
~50 Hz
```

The control loop performs the following sequence each cycle:

1. Read latest motion command `(v, w)`
2. Apply safety checks
3. Process the motion conditioning pipeline
4. Convert commands into motor outputs
5. Update PWM signals

Separating command reception from actuation ensures deterministic motor control.

---

# 5. Motion Conditioning Pipeline

Raw motion commands from the UI are not sent directly to the motors.

Instead they pass through a series of processing stages that shape the motion behavior.

```
(target_v, target_w)
        │
        ▼
Deadband
        │
        ▼
Expo Shaping
        │
        ▼
Turn Attenuation
        │
        ▼
Differential Mixer
        │
        ▼
Center/Diff Decomposition
        │
        ▼
Slew Limiting
        │
        ▼
(left_cmd, right_cmd)
```

These stages improve:

- drivability
- stability
- mechanical stress
- control smoothness


The conditioning pipeline is introduced progressively through the development phases.

### Observability of the Signal Pipeline

During later development phases, telemetry can expose the internal signals of the motion pipeline so that the browser UI can display how commands evolve through the control system.

Example observable signals include:

- `target_v`, `target_w`
- `after_deadband_v`, `after_deadband_w`
- `after_expo_v`, `after_expo_w`
- `after_turn_attenuation_v`, `after_turn_attenuation_w`
- `left_cmd`, `right_cmd`
- `after_slew_left_cmd`, `after_slew_right_cmd`

Conceptually this looks like the following pipeline with **telemetry taps**:

```
(target_v, target_w)
        │
        ▼
Deadband
        │   ── telemetry → after_deadband_v/w
        ▼
Expo Shaping
        │   ── telemetry → after_expo_v/w
        ▼
Turn Attenuation
        │   ── telemetry → after_turn_attenuation_v/w
        ▼
Differential Mixer
        │   ── telemetry → left_cmd/right_cmd
        ▼
Center/Diff Decomposition
        ▼
Slew Limiting
        │   ── telemetry → after_slew_left_cmd/right_cmd
        ▼
Motor Driver
```

Visualizing these signals in the UI helps students understand how each algorithm in the pipeline modifies the command before it reaches the motors.

This observability is introduced during the **telemetry phase** of the development roadmap.

---

# 6. Motor Control Layer

After the motion pipeline produces left and right track commands, the system converts them into motor driver signals.

Each motor command is decomposed into:

```
direction  → forward / reverse
magnitude  → PWM duty cycle
```

The ESP32 then drives the H-bridge motor driver using these signals.

The motor driver supplies the required current to the physical motors.

---

# 7. Physical Hardware Layer

The physical hardware consists of:

```
ESP32 controller
H‑bridge motor driver
Brushed DC gear motors
Tracked drivetrain
Battery power system
```

The motors used in the reference platform do **not include encoders**, meaning the system initially operates in **open-loop control**.

Because of this limitation:

- equal PWM does not guarantee equal speed
- the robot may drift while driving straight

Later upgrades may add encoder feedback to enable closed-loop speed control.

---

# 8. Safety Layer

Safety mechanisms are built directly into the control system.

Key safety features include:

### Command Timeout Watchdog

If command messages stop arriving, the robot stops automatically.

### Emergency Stop

The user interface includes a manual stop control that immediately disables motor output.

### Safe Startup State

The robot begins in a safe idle state after boot and does not move until valid commands are received.

These safety mechanisms ensure the robot behaves predictably even under communication failures.

---

# 9. Relationship to Other Documents

This overview document acts as the **entry point** to the rest of the documentation.

Detailed information is provided in other documents:

### Architecture Document

Describes the full software design in detail.

### Development Phases

Explains how the system is built step by step.

### Hardware Setup

Describes the physical components and hardware limitations.

Together these documents form a complete description of the robot platform.

```
