

# Project Backlog

This document contains the implementation backlog for the tracked robot control system.

While the **development phases document** explains the conceptual progression of the system, this backlog describes the **actual engineering work required to build it**.

The backlog is structured using the following hierarchy:

Phase → Epic → Story → Tasks

Phases correspond directly to the phases defined in the development roadmap.

---

# Phase 1 — End-to-End Basic Drive

Goal: create a complete vertical slice from browser UI to motor actuation.

## Epic: Browser Control Interface

### Story: Implement Minimal Browser UI

Tasks:

- create `index.html` page served by ESP32
- add simple layout for control interface
- implement virtual joystick widget
- normalize joystick output to `(v, w)` motion commands

### Story: Connection State Feedback

Tasks:

- display connection status in UI
- show reconnect state
- disable joystick when not connected

---

## Epic: WebSocket Communication

### Story: WebSocket Server on ESP32

Tasks:

- configure asynchronous web server
- implement WebSocket endpoint
- accept browser connections

### Story: Motion Command Messages

Tasks:

- define `(v, w)` command message format
- implement command serialization in UI
- implement message parsing on ESP32

### Story: Continuous Command Streaming

Tasks:

- implement fixed-rate command transmission
- ensure UI sends commands even when joystick position does not change

---

## Epic: Motion Command Handling

### Story: Shared Command State

Tasks:

- create shared structure for latest `(v, w)` command
- update state from WebSocket handler
- protect shared command access between WebSocket handling and control loop execution
- use an appropriate synchronization approach such as `volatile`, critical sections, or a mutex depending on the final runtime design

---

## Epic: Control Loop Runtime

### Story: Implement Periodic Control Loop

Tasks:

- create fixed-rate control loop
- implement loop timing (~50 Hz target)
- read latest motion command each iteration
- run the control loop in its own FreeRTOS task using `vTaskDelayUntil()` for deterministic timing

---

## Epic: Differential Drive Mixer

### Story: Implement Differential Mixing

Tasks:

- compute `left = v - w`
- compute `right = v + w`
- implement output normalization

---

## Epic: Motor Driver Abstraction

### Story: Motor Control Layer

Tasks:

- convert signed command to direction + PWM
- implement motor driver interface
- connect PWM outputs to motor driver pins

---

# Phase 2 — Motion Quality and Drivability

Goal: improve driving behavior and control smoothness.

## Epic: Input Conditioning

### Story: Deadband Filtering

Tasks:

- implement deadband around zero input
- suppress small joystick noise

### Story: Expo Shaping

Tasks:

- implement exponential response curve
- improve fine control near center stick

---

## Epic: Motion Behavior Conditioning

### Story: Turn Attenuation

Tasks:

- reduce turn authority at high forward speed
- maintain stability while driving

---

## Epic: Motion Decomposition

### Story: Center/Differential Decomposition

Tasks:

- split commands into center thrust and differential component

---

## Epic: Motion Smoothing

### Story: Slew Limiting

Tasks:

- implement center slew with separate acceleration and deceleration limits
- implement differential slew limiting
- maintain persistent `current_c` and `current_d` state between control-loop ticks

---


## Epic: Signal Reconstruction

### Story: Rebuild Motor Commands

Tasks:

- recombine center and differential signals
- normalize output commands

## Epic: Motion Conditioning Pipeline

### Story: Wire Conditioning Stages Together

Tasks:

- call deadband → expo → turn attenuation → differential mixer → center/diff decomposition → slew limiting → reconstruction in sequence inside the control loop
- ensure normalization after reconstruction when required

---

# Phase 3 — Telemetry and Observability

Goal: make the internal behavior of the control system visible.

## Epic: Telemetry Transport

### Story: Telemetry Message Channel

Tasks:

- implement telemetry message format
- transmit telemetry via WebSocket
- implement telemetry rate limiting (5–10 Hz target) to avoid unnecessary network congestion

---

## Epic: Telemetry Signal Extraction

### Story: Expose Internal Control Signals

Tasks:

- publish `target_v` and `target_w`
- publish `after_deadband_v` and `after_deadband_w`
- publish `after_expo_v` and `after_expo_w`
- publish `after_turn_attenuation_v` and `after_turn_attenuation_w`
- publish `left_cmd` and `right_cmd`
- publish `after_slew_left_cmd` and `after_slew_right_cmd`
- publish control loop execution timing

---

## Epic: Dashboard UI

### Story: Telemetry Visualization

Tasks:

- display telemetry values in UI
- plot signal graphs
- update signals in real time

---

# Phase 4 — Safety and Network Robustness

Goal: ensure safe robot behavior under failure conditions.

## Epic: Command Watchdog

### Story: Command Timeout Detection

Tasks:

- track timestamp of last command
- stop motors when timeout occurs

---

## Epic: Emergency Stop System

### Story: Implement E-Stop

Tasks:

- implement emergency stop command
- latch stop state
- override motor outputs

---

## Epic: Startup Safety

### Story: Safe Boot State

Tasks:

- initialize motors to zero output
- block motion until valid command received

---

## Epic: Connection State Management

### Story: Robust Reconnection Handling

Tasks:

- reset command state on reconnect
- prevent replay of stale commands

---

# Phase 5 — Hardware Calibration and Tuning

Goal: adapt software behavior to real-world hardware.

## Epic: Trim Calibration

### Story: Drift Compensation

Tasks:

- implement left/right trim parameter
- apply trim during mixing stage

---

## Epic: Minimum PWM Calibration

### Story: Motor Dead-Zone Compensation

Tasks:

- determine minimum PWM thresholds
- implement continuous remapping from command deadband to `min_pwm` threshold
- support separate `min_pwm_left` and `min_pwm_right` values while preserving direction and smoothness at the boundary

---

## Epic: Runtime Parameter Tuning

### Story: Adjustable Control Parameters

Tasks:

- expose tuning parameters in UI
- update parameters at runtime

Parameters include:

- `deadband`
- `expo`
- `turn attenuation`
- `slew limits`

---

## Epic: Persistent Configuration

### Story: Store Parameters in NVS

Tasks:

- implement configuration storage
- load parameters at startup
- implement save/apply workflow
- implement bounds checking and validation for persisted parameters before applying them at boot

---

# Phase 6 — Closed-Loop Upgrade (Future)

Goal: transition from open-loop to feedback-based control.

## Epic: Encoder Integration

### Story: Read Encoder Signals

Tasks:

- configure encoder inputs
- implement pulse counting

---

## Epic: Speed Measurement

### Story: Compute Motor Speed

Tasks:

- convert encoder pulses to velocity
- filter speed estimates

---

## Epic: Closed-Loop Control

### Story: Implement PID Controller

Tasks:

- compute speed error
- implement PID correction
- adjust motor commands

---

## Epic: Closed-Loop Integration

### Story: Integrate Feedback Control

Tasks:

- integrate PID with control pipeline
- maintain compatibility with safety systems
