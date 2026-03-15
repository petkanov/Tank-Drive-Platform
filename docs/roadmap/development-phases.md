
# Development Phases Roadmap

## Purpose of This Document

This document describes the **development roadmap** for the Tank Drive Platform project.

It is intentionally different from the architecture document.

- The **architecture document** explains how the final system is designed.
- The **roadmap document** explains how the system should be built step by step.
- The **backlog document** will break each phase down into epics, stories, and tasks.

This project is not only meant to produce a working robot. It is also meant to support a **teaching journey** in which each phase produces a working result, exposes real limitations, and creates a clear reason for the next phase.

That teaching angle is not a side detail. It is one of the strengths of this project.

The student should not be dropped directly into the final architecture and told to accept it on faith. Instead, the student should see the system evolve from a naive but functional version into a much more disciplined and professional design.

Each phase therefore has four purposes:

1. produce a working system
2. expose the limits of the current version
3. motivate the next architectural improvement
4. teach one major engineering idea at a time

That is the core philosophy of this roadmap.

---

## Roadmap Design Principles

The roadmap is intentionally structured so that **every phase ends with a demonstrable working robot**.

That matters for both engineering and teaching.

From an engineering perspective, this reduces risk because the project is validated incrementally instead of being built as one giant all-or-nothing system.

From a teaching perspective, this is even more important. Students should repeatedly experience the following pattern:

- build something simple
- test it on real hardware
- observe what is wrong with it
- understand why the current design is insufficient
- introduce a new concept that solves a real problem

This makes abstract control ideas tangible.

The intended learning arc is:

- naive but working drive
- smoother and more stable drive
- observable and diagnosable drive
- safer and more robust drive
- tunable and hardware-aware drive
- future upgrade to closed-loop precision drive

The system should therefore evolve in a very deliberate order:

```text
working → smoother → observable → safer → tunable → precise
```

## Phase Overview (Quick Reference)

The following table provides a high-level overview of the learning journey. It helps readers quickly understand what each phase introduces and what visible improvement students should expect.

| Phase | Key Concept Introduced | Visible Improvement |
|------|------------------------|--------------------|
| Phase 1 | End-to-end control pipeline | The robot moves and can be driven from the browser |
| Phase 2 | Motion conditioning | Driving becomes smoother and easier to control |
| Phase 3 | Telemetry and observability | Internal signals become visible in the UI |
| Phase 4 | Safety and fail-safe behavior | The robot stops safely under failure conditions |
| Phase 5 | Calibration and tuning | The robot adapts to real hardware imperfections |
| Phase 6 | Closed-loop feedback control | Motion becomes stable and regulated with PID |

This table is intentionally simple. The rest of the document explains each phase in detail.

---

## Relationship to the Architecture Document

# The architecture document describes the target open-loop system in a clean and professional way.
#
# This roadmap does **not** replace that architecture.
#
# Instead, it defines the order in which the ideas from that architecture should be introduced.
#
# Some concepts appear in the architecture as part of the final design, but they should not all be implemented at once. The roadmap is what decides when each concept enters the system.
#
# For example:
#
# - the architecture may describe the full motion conditioning pipeline
# - the roadmap decides that deadband, expo, turn attenuation, and slew limiting belong to a later phase rather than the very first implementation
#
# That separation is healthy.

## System Metrics

Although this document focuses on development phases rather than final specifications, it is still useful to define a few **system-level metrics** that guide engineering decisions throughout the project.

These metrics help students understand that robotics systems are not judged only by whether they "work", but by measurable behavior.

Recommended baseline metrics for the platform include:

- Control loop frequency: target ≥ 50 Hz
- Command latency (UI → robot response): target < 100 ms
- Telemetry rate: 5–10 Hz
- Watchdog stop latency: < 100 ms after command timeout

These values are not strict guarantees in early phases. They serve as reference points that the implementation should gradually approach as the system matures.

## Testing Philosophy

The roadmap intentionally encourages **frequent testing on real hardware**.

Each phase should include validation at three levels:

1. **Algorithm-level validation**
   - verify differential mixer math
   - verify deadband and shaping behavior

2. **System integration validation**
   - verify WebSocket communication
   - verify command reception and parsing
   - verify control loop timing

3. **Hardware validation**
   - verify correct motor direction
   - verify PWM scaling
   - verify safe stop behavior

Students should be encouraged to test incrementally rather than waiting for the entire architecture to be implemented.

This reinforces an important engineering practice:

> robotics systems should be validated continuously, not only after they are "finished".

## Known Engineering Risks

Even a small robotics platform contains several practical risks that should be acknowledged explicitly.

Typical issues students may encounter include:

- left and right motor mismatch causing drift
- drivetrain friction differences
- Wi‑Fi latency or packet loss
- ESP32 scheduling jitter affecting control timing
- PWM dead zones at low duty cycles

Identifying these risks early helps students understand that many robotics problems originate from **physical reality**, not purely from software mistakes.

# Phase 1 — End-to-End Basic Drive Bring-Up

*Primary concept introduced in this phase: establishing the complete end-to-end control pipeline from browser input to motor output.*

## Goal

Create the **first complete vertical slice** of the system:

- web UI
- WebSocket communication
- command reception on ESP32
- periodic control loop
- differential mixing
- motor output to the drivers

This first phase must already allow the robot to be driven from a browser.

That point is critical.

The first phase should not rely on serial commands or artificial test harnesses as the primary demonstration. Those can still be useful during debugging, but the real teaching value comes from showing the **entire flow working from the very beginning**:

```text
browser joystick → Wi-Fi/WebSocket → ESP32 → control loop → PWM → motors
```

That gives students immediate payoff and makes the project feel real from day one.

## Why This Phase Comes First

Before introducing conditioning, safety refinements, and calibration infrastructure, the robot must first simply move under end-to-end control.

This first version is intentionally naive.

It is allowed to be:

- twitchy
- uneven
- crude
- awkward to drive
- imperfect during turning

That is not failure. That is the teaching setup.

Students should see a real working robot and also immediately feel its weaknesses.

## What Should Be Implemented

This phase should include only the minimum pieces required for full-stack motion:

### 1. Minimal Web UI

A crude but functional browser page should be served by the ESP32.

The UI can be simple. It does not need polishing yet.

It should include:

- a minimal virtual joystick or equivalent motion control widget
- a visible connection state
- basic display of current `v` and `w` values if practical

The point is not UI beauty. The point is that the control path is real.

### 2. WebSocket Command Streaming

The browser sends normalized motion intent values:

```text
(v, w)
```

at a controlled rate.

The protocol can be very simple in this phase.

### 3. Shared Motion Command State

The ESP32 stores the latest command instead of directly writing motor outputs inside the network callback.

Even in the naive first phase, this runtime ownership model should already be correct.

That is worth teaching early because it prevents a bad architectural habit from becoming the project foundation.

### 4. Periodic Control Loop

A fixed-rate loop updates motor outputs.

In this first phase, the loop can be simple:

1. read latest command
2. perform differential mixing
3. normalize if needed
4. convert to direction + PWM
5. update motor outputs

### 5. Differential Mixer

Implement the basic equations:

```text
left_cmd  = v - w
right_cmd = v + w
```

### 6. Motor Driver Layer

Implement the hardware abstraction that turns signed commands into:

- direction pins
- PWM duty cycle

## Expected Outcome

By the end of Phase 1, the robot should be drivable from the browser.

It will already demonstrate:

- end-to-end architecture
- real wireless control
- basic differential drive behavior
- turn-in-place capability
- curved motion

## Definition of Done

Phase 1 is considered complete when:

- the browser successfully connects to the ESP32
- joystick input generates `(v, w)` commands
- the robot responds to forward, reverse, and turning commands
- differential drive behaviors (turn in place and curved motion) are visible
- the control loop runs continuously without blocking network handling

## Demonstration at the End of the Phase

Students should be able to open the browser interface and drive the robot in real time.

The demonstration should show:

- connection from the browser to the ESP32
- joystick movement producing motion commands
- the robot responding to forward, reverse, and turning commands
- visible differential drive behavior (turn-in-place and curved motion)

The robot will still feel crude and twitchy, and that is intentional. The goal of this demo is simply to prove that the complete end‑to‑end control chain works.

## Expected Problems

This version should visibly expose problems such as:

- twitchy response near joystick center
- jerky acceleration
- ugly turning transitions
- poor straight-line behavior
- inconsistent low-speed response

Those problems are not a bug in the roadmap. They are the reason Phase 2 exists.

## Teaching Value

This phase teaches the student that a robot can be made to work surprisingly quickly, but also that “working” is not the same thing as “good.”

That distinction sets up the rest of the course very naturally.

---

# Phase 2 — Motion Quality and Drivability

*Primary concept introduced in this phase: motion conditioning to improve manual drivability and reduce physically harsh behavior.*

## Goal

Transform the naive working robot into a robot that feels substantially better to drive.

This phase introduces the **motion conditioning layer**.

The purpose is not yet precision control. The purpose is to improve **manual drivability** and reduce physically ugly behavior on open-loop hardware.

## Why This Phase Comes Second

Students need to first experience the ugly version before they can appreciate these improvements.

If conditioning is introduced too early, it becomes abstract. If it is introduced after the raw Phase 1 demonstration, its value becomes obvious.

## What Should Be Implemented

### 1. Deadband Filtering

Suppress tiny input values near zero.

This eliminates joystick noise and prevents creeping.

### 2. Expo Input Shaping

Apply a nonlinear response curve so the robot is gentler near center stick while preserving full-scale output.

This makes low-speed manual driving far more controllable.

### 3. Speed-Based Turn Attenuation

Reduce turning aggressiveness as forward speed increases.

This makes the robot feel more stable during motion.

### 4. Optional Low-Speed Steering Boost

If included in the architecture, this can help overcome low-speed steering weakness caused by friction and dead zones.

### 5. Center / Differential Decomposition

Convert mixed commands into:

- center thrust
- turning differential

This allows motion smoothing to be applied in a physically meaningful way.

### 6. Slew Limiting

Introduce separate rate limiting for:

- center acceleration / deceleration
- differential buildup

This prevents violent transitions and makes the robot feel far more disciplined.

### 7. Left / Right Reconstruction

Reconstruct the motor commands after conditioning.

## Expected Outcome

By the end of Phase 2, the robot should feel noticeably more refined.

Students should be able to observe:

- smoother starts
- smoother stops
- better center-stick control
- less violent turning transitions
- more stable forward motion while steering

## Definition of Done

Phase 2 is complete when the robot demonstrates noticeably improved drivability:

- small joystick movements no longer cause twitching
- acceleration changes appear smooth rather than abrupt
- steering while moving forward feels more stable
- command transitions are visibly less violent

## Demonstration at the End of the Phase

Students should repeat the Phase 1 driving demo and directly compare the driving feel.

The demonstration should highlight:

- smoother starts and stops
- improved control near center stick
- reduced twitchiness
- more stable steering while moving forward

Students should clearly feel that the robot is easier to drive even though the hardware has not changed.

## Expected Remaining Problems

Even after this phase, the robot still lacks:

- communication robustness
- proper fail-safe behavior
- calibration support
- encoder feedback

So the robot behaves much better, but it is still not yet trustworthy as a system.

## Teaching Value

This phase teaches one of the most important engineering lessons in the project:

> the difference between “raw control” and “conditioned control.”

It shows students that a lot of good robotics behavior comes not from magic, but from disciplined shaping of commands before they hit the hardware.

## Visualization Opportunity for the Course

This phase creates an excellent opportunity to introduce **live signal visualization** in the browser UI.

Instead of showing only the robot's physical movement, the interface can display simple plots of internal control signals, for example:

- `target_v`
- `after_deadband_v`
- `after_expo_v`
- `after_turn_attenuation_v`
- `left_cmd`
- `right_cmd`
- `after_slew_left_cmd`
- `after_slew_right_cmd`

Students can then directly observe how the motion conditioning pipeline transforms the original commands.

For example, they can see how:

- deadband removes small joystick noise
- expo reshapes the response curve
- turn attenuation changes steering authority as speed increases
- slew limiting smooths abrupt changes

This turns the control pipeline from an abstract concept into something **visually intuitive**.

Seeing the signals evolve in real time while driving the robot makes the learning moment far more powerful than simply reading equations or code.

In teaching practice, this moment is often one of the most satisfying parts of the entire course because students suddenly understand *why* these algorithms exist.

### Signal Pipeline Diagram

The visualization can follow the same structure as the internal motion pipeline implemented in the firmware. A simple diagram like the following helps students understand how the signal evolves step by step:

```text
Joystick Input
   │
   │  (target_v / target_w)
   ▼
Deadband Filter
   │
   │  (after_deadband_v / after_deadband_w)
   ▼
Expo Shaping
   │
   │  (after_expo_v / after_expo_w)
   ▼
Turn Attenuation
   │
   │ Conditioned v/w 
   │  (after_turn_attenuation_v / after_turn_attenuation_w)
   ▼
Differential Mixer
   │
   │  (left_cmd / right_cmd)
   ▼
Center / Diff Decomposition
   │
   ▼
Slew Limiting
   │
   │ Reconstructed left/right 
   │  (after_slew_left_cmd / after_slew_right_cmd)
   ▼
Motor Driver
   │
   ▼
PWM Output
```

This diagram mirrors the firmware architecture and makes it easier for students to map the code, the UI telemetry plots, and the physical robot behavior to the same mental model.

When students see the plotted signals alongside this pipeline, the relationship between algorithms and motion becomes extremely clear.

### Consistent Signal Naming Between Code, UI, and Diagrams

To reduce cognitive load for students, the telemetry signals shown in the UI should use **exactly the same names** that appear in the pipeline diagram and in the firmware code.

Using consistent naming across all layers helps learners connect three things simultaneously:

- the **diagram** they see in the documentation
- the **variables** used in the firmware
- the **signals** plotted in the browser UI

A recommended signal naming scheme is:

```text
target_v
after_deadband_v
after_expo_v
after_turn_attenuation_v
left_cmd
right_cmd
after_slew_left_cmd
after_slew_right_cmd
```

With this approach, a student can read the code, look at the signal plots, and reference the pipeline diagram without mentally translating between different naming conventions.

This small consistency detail significantly improves clarity during the course and helps students build a correct mental model of how the control pipeline transforms commands step by step.

---

# Phase 3 — Telemetry and Observability

*Primary concept introduced in this phase: system observability through telemetry flowing from the ESP32 back to the browser UI.*

## Goal

Turn the browser interface from a simple **remote control** into a **basic monitoring dashboard**.

Up to this point the UI only sends commands to the robot. In real robotic systems, it is equally important to observe what the system is doing internally.

This phase introduces **telemetry**, allowing the ESP32 to send diagnostic data back to the browser.

## Why This Phase Exists

Students often build control systems that are effectively "blind." When behavior becomes confusing, they have no visibility into what the firmware is actually doing.

Introducing telemetry at this stage teaches a powerful lesson:

> good systems are observable systems.

This concept becomes extremely valuable later when debugging control algorithms, tuning parameters, or diagnosing hardware issues.

Placing telemetry after Phase 2 is intentional. At this point the robot already has a motion pipeline worth inspecting, so telemetry can expose interesting internal signals such as control loop timing, raw command values, conditioned command values, and motor outputs.

## What Should Be Implemented

### 1. Telemetry Message Channel

Extend the WebSocket communication so the ESP32 can send structured data messages back to the browser.

These messages should be separate from control commands.

### 2. Basic Telemetry Signals

Start with a few simple but meaningful values:

- `target_v` and `target_w`
- `after_deadband_v`
- `after_expo_v`
- `after_turn_attenuation_v`
- `left_cmd` and `right_cmd`
- `after_slew_left_cmd` and `after_slew_right_cmd`
- control loop execution time

Optional additions:

- battery voltage
- Wi-Fi signal strength

### 3. Telemetry Transmission Rate

Telemetry should be sent at a moderate rate (for example 5–10 Hz) so it does not overload the network or the UI.

Important teaching note: telemetry should never compete with control commands for bandwidth or responsiveness. If telemetry messages are sent too frequently, they can increase WebSocket traffic and introduce noticeable lag in the control path. A moderate "Goldilocks" rate such as 5–10 Hz provides useful observability without degrading driving responsiveness.

### 4. Dashboard Elements in the UI

The browser page should display the telemetry values in a simple form, such as:

- numeric readouts
- small status indicators
- simple graphs if desired

The UI still remains intentionally simple at this stage. The goal is visibility, not polished visualization.

## Expected Outcome

By the end of this phase, the browser interface becomes both:

- a **control surface**
- a **diagnostic dashboard**

Students can now see what the robot believes it is doing, not just what they asked it to do.

## Definition of Done

Phase 3 is complete when:

- telemetry messages are transmitted from the ESP32 to the browser
- telemetry appears in the dashboard UI
- signal values update continuously while the robot is being driven
- telemetry transmission does not interfere with driving responsiveness

## Demonstration at the End of the Phase

Students should drive the robot while observing live telemetry in the browser dashboard.

The demo should show:

- control commands being sent to the robot
- telemetry messages flowing back to the UI
- internal signals changing in real time

This is the moment where the system stops being a black box and becomes observable.

## Teaching Value

This phase introduces an idea that professional robotics engineers rely on constantly:

> If you cannot observe your system, you cannot debug it.

Telemetry will later become extremely useful when tuning parameters in Phase 5 and when analyzing control behavior in the closed-loop upgrade.

---

# Phase 4 — Safety and Network Robustness

*Primary concept introduced in this phase: safe behavior under communication failure and explicit emergency stop control.*

## Goal

Make the robot behave safely and predictably when the communication link misbehaves or the operator needs to stop the system immediately.

This phase upgrades the system from “nice demo” to “something you can trust more.”

## Why This Phase Comes Fourth

The first two phases focus on making the robot move and making it feel good.

Only after students have seen the robot behave under real control does it make sense to confront the ugly realities of Wi-Fi control:

- packet loss
- disconnects
- stale commands
- stuck browser state
- unsafe startup conditions

This phase teaches that real systems must be safe under failure, not only impressive when everything goes well.

## What Should Be Implemented

### 1. Command Timeout Watchdog

The robot must stop if valid commands stop arriving within the allowed timeout window.

This logic must be based on heartbeat freshness, not merely socket state.

### 2. Emergency Stop

Introduce an E-stop command path that:

- overrides normal motion behavior
- latches until explicitly cleared
- disables output immediately

### 3. Startup Safety

Ensure the robot boots in a safe non-moving state.

### 4. Reconnect Handling

UI behavior and firmware behavior should both become explicit:

- UI resets joystick to neutral on disconnect
- reconnect is handled cleanly
- stale motion is not replayed automatically

## Expected Outcome

By the end of Phase 4, the robot should be:

- much safer
- more resilient to network issues
- more trustworthy during demonstrations

## Definition of Done

Phase 4 is complete when:

- the robot stops automatically when command packets stop arriving
- emergency stop immediately disables motor output
- the system starts in a safe idle state after boot
- reconnecting the UI does not replay stale motion commands

## Demonstration at the End of the Phase

Students should intentionally trigger failure scenarios and observe the robot responding safely.

Example demonstrations:

- stop sending commands and verify the watchdog stops the robot
- disconnect Wi‑Fi and verify the robot halts
- trigger the emergency stop and verify immediate motor shutdown

This demo emphasizes that safe failure behavior is just as important as normal operation.

## Expected Remaining Problems

The robot is still open-loop and still hardware-dependent.

It may drive better and more safely, but its behavior is still sensitive to real motor differences and real mechanical imperfections.

That is the job of Phase 5.

## Teaching Value

This phase teaches a brutally practical lesson:

> embedded systems are judged not only by how they move, but by how they fail.

That is exactly the kind of lesson that sticks with students.

---

# Phase 5 — Hardware Calibration and Tuning Infrastructure

*Primary concept introduced in this phase: adapting the software to real-world drivetrain imperfections through calibration and tunable parameters.*

## Goal

Make the system adaptable to the real chassis, the real motors, and the real drivetrain imperfections.

This phase introduces calibration as a first-class engineering concern rather than an afterthought.

## Why This Phase Comes Fifth

Calibration only becomes meaningful after:

- the robot already moves
- the motion pipeline already exists
- safety behavior already exists

At this point students can finally tune something real rather than tuning an incomplete prototype.

## What Should Be Implemented

### 1. Trim Calibration

Support left/right trim to compensate for consistent motor mismatch and drift.

### 2. Minimum Effective PWM Calibration

Empirically determine the minimum usable PWM for each motor.

Support separate thresholds if needed:

- `min_pwm_left`
- `min_pwm_right`

### 3. Parameter Tuning

Expose and tune key parameters such as:

- deadband
- expo factor
- turn attenuation factor
- center acceleration limit
- center deceleration limit
- differential limit
- trim
- minimum PWM values

### 4. Persistence via NVS

Store calibration parameters so tuning survives reboot.

When teaching this feature, it is also important to mention flash memory wear. Non‑volatile storage should not be written continuously while the user adjusts sliders in the UI. Instead, parameters should only be committed to NVS when the user explicitly presses a "Save" or "Apply" button. This mirrors good embedded practice and avoids unnecessary flash write cycles.

### 5. Calibration UI / Control Panel

If included in the architecture, create a tuning interface that allows live adjustment and testing.

This is very powerful both practically and pedagogically.

## Expected Outcome

By the end of Phase 5, the robot should be:

- tuned to its real hardware
- easier to keep driving straight
- more consistent at low speed
- more convenient to refine over time

## Definition of Done

Phase 5 is complete when:

- calibration parameters can be adjusted during operation
- trim can compensate for straight‑line drift
- minimum PWM values allow reliable low‑speed motion
- parameters persist across reboot using NVS

## Demonstration at the End of the Phase

Students should tune parameters using the calibration interface and immediately observe the effect on the robot.

Example demonstrations:

- adjusting trim to correct drift
- modifying expo or deadband and observing driving feel changes
- changing minimum PWM values and testing low‑speed behavior

This phase demonstrates that the same software can be adapted to different physical robots through calibration.

## Expected Remaining Problems

Even a well-tuned open-loop robot still cannot truly regulate actual motion.

The remaining limitation is fundamental:

- no feedback
- no real speed measurement
- no real correction of wheel/track speed error

This naturally motivates the final future phase.

## Teaching Value

This phase teaches that hardware reality matters.

It shows students that good robotics is not just equations and software elegance. It is also measurement, tuning, iteration, and respect for physical imperfections.

---

# Phase 6 — Encoder-Based Closed-Loop Upgrade (Future Phase)

*Primary concept introduced in this phase: closed-loop control using encoder feedback and PID-style regulation.*

## Goal

Upgrade the platform from open-loop effort control to closed-loop speed control.

This is the phase where the system gains the ability to measure motion and correct errors rather than merely shaping commands intelligently.

## Why This Phase Is Last

Closed-loop control makes the most sense only after students already understand:

- differential drive basics
- naive open-loop behavior
- motion conditioning
- safety logic
- hardware calibration

At that point PID and encoder feedback stop feeling mystical. They become the logical next step.

## What Should Be Implemented

### 1. Encoder Integration

Add hardware capable of measuring wheel or shaft rotation.

### 2. Speed Measurement Layer

Compute actual motor or track speed from encoder data.

### 3. Closed-Loop Control

Introduce PID or another regulator that compares:

- desired speed
- measured speed

and adjusts output accordingly.

### 4. Integration with Existing Architecture

Keep the existing architecture shape intact.

The motion intent abstraction, transport, control loop structure, safety logic, and general layering should remain. The major change is that the motor command stage now becomes feedback-aware.

## Expected Outcome

By the end of this phase, the robot can move from:

- open-loop effort control

to:

- measured and corrected speed control

That is the natural pinnacle of the learning journey.

## Definition of Done

Phase 6 is complete when:

- encoder signals are successfully read by the ESP32
- motor speed can be estimated from encoder data
- closed‑loop control adjusts output based on speed error
- constant‑speed commands remain stable despite disturbances

## Demonstration at the End of the Phase

Students should compare open‑loop driving with closed‑loop speed control enabled.

Example demonstrations:

- commanding a constant speed and observing stable motion
- comparing behavior on different surfaces
- observing how feedback corrects disturbances

This demonstration provides the final payoff of the entire learning journey.

## Teaching Value

This phase gives students the payoff for everything that came before.

Instead of presenting PID as a textbook chapter floating in space, this roadmap makes PID the answer to a real problem students have already felt with their own hands.

That is exactly how advanced ideas should be taught.

---

# Summary of the Learning Journey

The complete journey is:

```text
Phase 1 — Make it work
Phase 2 — Make it drive well
Phase 3 — Make it observable and diagnosable
Phase 4 — Make it safe and robust
Phase 5 — Make it tunable for real hardware
Phase 6 — Make it precise with feedback
```

That progression is strong for both engineering and teaching because every phase has a distinct purpose and every transition has a clear justification:

- a visible outcome
- clear deficiencies
- a strong motivation for the next phase

---

# Recommended Relationship Between Documents

To keep the project documentation clean:

- `architecture.md` should describe the system design
- `development-phases.md` should describe the phase roadmap
- `backlog.md` should describe implementation work using the hierarchy:

```text
Phase
  Epic
    Story
      Tasks
```

That separation keeps the project understandable even as it grows.

---

# Final Position

This phase-based roadmap is not just a planning trick.

It is one of the strongest parts of the whole project.

It turns the system into both:

- a well-structured engineering effort
- a genuinely strong educational journey

That combination is rare, and it is exactly why this project can become a very compelling course rather than just another robot demo.