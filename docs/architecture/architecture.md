Below is architecture summary specifically for open-loop DC motors without encoders.
Nothing assumes PID or feedback. The system is honest about what the hardware can and cannot do while still keeping the architecture clean and future-ready.

⸻

Comprehensive System Summary (Open-Loop Version)

Tracked Robot Drive System (Proof-of-Concept)

This project is a proof-of-concept tracked robot built around an ESP32, two brushed DC motors, and external H-bridge motor drivers. The robot uses a differential-drive tracked chassis, meaning the left and right tracks are driven independently.

Unlike advanced robotics platforms, the current hardware does not include wheel or shaft encoders. This means the robot cannot measure its actual track speed. The system therefore operates open-loop: commands represent motor effort, not guaranteed physical motion.

The purpose of this architecture is to build a clean, layered control system that produces smooth and safe manual control today, while remaining ready for future upgrades such as encoder feedback and closed-loop speed regulation.

The architecture focuses on:
	•	motion-intent control
	•	deterministic actuation timing
	•	smooth and predictable behavior
	•	strong safety guarantees
	•	extensibility for future closed-loop control

⸻

1. Differential Drive Motion Model

The robot uses a differential drive system, where motion is achieved by controlling the relative speeds of the left and right tracks.

The motion model is expressed in terms of motion intent:
	•	linear velocity (v) – forward/backward movement intent
	•	angular velocity (w) – turning intent

These inputs are converted to track commands using the differential mixing equations:

left  = v - w
right = v + w

This produces all required behaviors:

v	w	Behavior
>0	0	straight forward
<0	0	straight backward
0	>0	rotate right
0	<0	rotate left
≠0	≠0	curved motion

The mixer produces normalized motor commands, not physical speeds.

Since the robot lacks encoders, these values represent desired motor effort, not guaranteed track velocity.

⸻

2. Open-Loop Motion Control

Because the robot does not measure track speed, the system operates open-loop.

This means:

The firmware cannot know:
	•	the real rotational speed of the motors
	•	the real velocity of the tracks
	•	whether the robot is actually moving
	•	whether both tracks move equally

Instead, the firmware sends PWM effort commands to the motors and relies on mechanical consistency.

Consequences of open-loop control:
	•	equal PWM does not guarantee equal track speed
	•	the robot may drift while driving straight
	•	turning radius varies with load
	•	battery voltage changes behavior
	•	floor surface changes behavior

The architecture explicitly acknowledges these limitations rather than pretending they do not exist.

Future versions may add encoders and closed-loop PID control, but that is outside the scope of this proof-of-concept.

⸻

3. Control Abstraction: Motion Intent

The system intentionally avoids controlling motors directly.

The correct abstraction is motion intent, expressed as (v, w).

The control sources (UI, joystick, etc.) send:

v ∈ [-1, 1]
w ∈ [-1, 1]

The firmware is responsible for:
	•	interpreting motion intent
	•	mixing track commands
	•	conditioning commands
	•	applying safety constraints
	•	converting commands to motor signals

This separation ensures the robot firmware owns all motion logic, while the UI remains simple.

⸻

4. System Layering

The architecture is structured as a layered control pipeline.

Layers:
	1.	Input layer
	2.	Transport layer
	3.	Shared command state
	4.	Periodic control loop
	5.	Differential mixer
	6.	Motion conditioning
	7.	Motor driver control
	8.	Safety system

Each layer has a clear responsibility.

This prevents tangled logic and keeps the firmware maintainable.

⸻

5. Virtual Joystick User Interface

The robot is controlled through a web UI served by the ESP32.

The UI includes a virtual joystick rather than directional buttons.

The joystick provides two axes:
	•	vertical axis → v
	•	horizontal axis → w

Advantages:
	•	natural control model
	•	continuous motion commands
	•	compatible with future physical joysticks
	•	allows turning while moving

UI features:
	•	joystick control
	•	emergency stop button
	•	connection status indicator
	•	command value display
	•	automatic joystick reset on disconnect

Optional future improvement:

A small "Calibration" panel can allow live adjustment of parameters such as:

- trim_left
- trim_right
- min_pwm_left
- min_pwm_right
- expo_factor
- turn_attenuation_k

These parameters can be stored in ESP32 NVS so tuning can occur live without recompiling firmware.

⸻

6. Communication Model

The UI communicates with the ESP32 using WebSocket over Wi-Fi.

Reasons for using WebSocket:
	•	low latency
	•	persistent connection
	•	bidirectional communication
	•	efficient streaming

The UI sends control packets continuously at 30–50 Hz.

These packets serve two purposes:
	1.	motion commands
	2.	heartbeat for connection monitoring

The firmware monitors the time since the last command packet to detect controller loss.

⸻

7. Shared Motion Command State

Incoming commands do not immediately drive the motors.

Instead, the receiver updates a shared latest-command state:

struct MotionCommand {
    float v;
    float w;
    uint32_t timestamp;
}

Only the most recent command matters.

Older commands are discarded.

This model ensures that network timing irregularities do not affect motor actuation.

⸻

8. Periodic Control Loop

Motor outputs are updated only inside a fixed-rate periodic control loop.

Typical period:

10–20 ms (50–100 Hz)

The control loop performs the following steps:
	1. check safety conditions
	2. check command timeout
	3. read latest motion command
	4. apply input deadband
	5. apply expo shaping
	6. apply speed-based turn attenuation
	7. compute differential mixing
	8. convert left/right targets into center/diff form
	9. apply center slew limiting
	10. apply diff slew limiting
	11. reconstruct left/right commands
	12. apply minimum effective PWM mapping
	13. convert to PWM and direction
	14. update motor outputs

The control loop provides deterministic actuation timing, independent of network packet arrival.

Implementation note (ESP32):

On ESP32 systems the control loop should run in its own FreeRTOS task using `vTaskDelayUntil()` for deterministic timing. This prevents timing drift that can occur when using `millis()` based loops and ensures motor updates occur at a stable rate (typically 50–100 Hz). Network callbacks should only update shared command state and must never directly control motors.

⸻

9. Differential Mixing

The mixer converts (v, w) into normalized track commands:

left_cmd  = v - w
right_cmd = v + w

Outputs are normalized so they stay within the valid range:

[-1.0 , +1.0]

This preserves the ratio between the tracks while respecting output limits.

Normalization implementation example:

```
max_mag = max(abs(left_cmd), abs(right_cmd))

if max_mag > 1.0:
    scale = 1.0 / max_mag
    left_cmd  = left_cmd  * scale
    right_cmd = right_cmd * scale
```

This preserves the ratio between tracks while preventing clipping when combining high forward speed with a turn command (for example "full forward + partial turn").

⸻

10. Motion Conditioning

Raw commands are unsuitable for direct motor output.

A conditioning layer transforms motion intent into stable motor signals suited to open-loop hardware.

Because the robot operates without encoders, this layer is one of the most important parts of the architecture. It does not correct motion using feedback. Instead, it prevents the firmware from issuing commands that are physically abrupt, twitchy, or unreliable on real tracked hardware.

The conditioning pipeline is:

(v, w) joystick intent
      ↓
deadband filtering
      ↓
expo input shaping
      ↓
speed-based turn attenuation
      ↓
differential mixing
      ↓
center/diff decomposition
      ↓
center slew limiting
      ↓
diff slew limiting
      ↓
left/right reconstruction
      ↓
minimum effective PWM mapping
      ↓
motor output

The motion conditioning layer performs the following stages.

Deadband filtering

Small values near zero are suppressed to prevent creeping caused by joystick noise, touch imprecision, or floating-point fuzz.

Applied conceptually as:

v = deadband(v)
w = deadband(w)

Exponential input shaping (expo)

Linear joystick mapping produces overly sensitive control near the center. To improve precision, joystick inputs are reshaped using a cubic exponential response curve.

The shaping function is:

`y = (1 - e)x + e x^3`

Where:

`x` = raw joystick input  
`y` = shaped output  
`e` = expo factor (typically 0.4–0.6)

Properties of this curve:

- small stick movements produce very gentle motor commands
- large stick movements still reach full output
- controllability near the center of the joystick improves dramatically

Applied to both axes:

`v = expo(v)`  
`w = expo(w)`

Speed-based turn attenuation

Turning authority should decrease as forward speed increases. This prevents the robot from issuing large differential track commands while moving quickly, which would otherwise cause instability or sudden direction changes.

The attenuation formula is:

`w' = w (1 - k|v|)`

Where:

`v` = forward motion intent  
`w` = original turn command  
`w'` = attenuated turn command  
`k` = turn attenuation factor (typically **0.7 – 0.8**)

Using a factor `k < 1` ensures that some steering authority always remains even at maximum speed.

Behavior (example with `k = 0.8`):

- if `v = 0` → full turning authority
- if `|v| = 0.5` → turning reduced by ~40%
- if `|v| = 1` → turning still retains ~20% authority

This avoids the **"full‑speed steering lockout"** problem that would occur if turning were reduced to zero at maximum forward throttle. The robot can still perform wide course corrections while moving quickly.

Applied conceptually as:

`w = w * (1 - k * abs(v))`

Differential mixing

After shaping, motion intent is converted into normalized left and right drive commands:

left_cmd  = v - w
right_cmd = v + w

These commands represent motor effort, not guaranteed physical speed.

Center / differential decomposition

Instead of conditioning left and right independently, the system converts them into:

c = (left_cmd + right_cmd) / 2
d = (right_cmd - left_cmd) / 2

Where:

c = forward/backward thrust
d = turning intensity

This allows the robot to control acceleration and turn buildup separately.

Center slew limiting

The center component is rate-limited to prevent abrupt acceleration and harsh braking.

Separate limits should be supported for:

- acceleration
- deceleration

This reduces drivetrain shock and power spikes.

Differential slew limiting

The differential component is rate-limited so turn imbalance builds progressively rather than instantly.

This is especially important for open-loop tracked robots because rapid left/right divergence makes the chassis lurch, scrub tracks, and feel unstable.

Left/right reconstruction

After center and differential components are limited, left and right commands are reconstructed:

left_cmd  = c - d
right_cmd = c + d

If needed, commands are normalized again to remain within the valid range, using the same max‑magnitude scaling method described in Section 9 (ratio‑preserving normalization).

Minimum effective PWM mapping

Small command magnitudes often fail to move a motor at all because of friction, gearbox resistance, and motor-to-motor variation.

To avoid useless low PWM values, commands above deadband are remapped to a minimum effective PWM threshold.

This threshold may differ per side and should support separate calibration values such as:

- min_pwm_left
- min_pwm_right

The overall purpose of this stage is to produce commands that are smooth, controllable, and physically meaningful for the real drivetrain.

⸻

11. Motor Driver Control

The motor layer converts normalized commands into hardware signals.

Each command is interpreted as:

sign → motor direction
magnitude → PWM duty cycle

Example:

left_cmd = -0.6
direction = reverse
PWM = 60%

The motor driver layer does not perform any motion decisions.

It only translates commands into electrical signals.

⸻

12. Safety System

Safety has the highest authority in the system.

The robot must stop when:
	•	commands stop arriving
	•	connection is lost
	•	emergency stop is triggered
	•	startup state is unsafe
	•	invalid command state occurs

Command timeout watchdog

If no valid command arrives within the timeout window:

motors stop immediately

Emergency stop

Emergency stop latches the system in a stopped state until manually cleared.

Startup safety

Motors remain disabled until the system is initialized and communication begins.

⸻

13. Wi-Fi Reliability

The system explicitly handles unreliable Wi-Fi conditions.

UI behavior:
	•	detect connection state
	•	attempt reconnection
	•	reset joystick on disconnect
	•	resume command streaming after reconnect

ESP32 behavior:
	•	accept reconnecting clients
	•	rely on command timeout watchdog
	•	reset command assumptions after disconnect

⸻

14. Command Streaming Rate

Commands are transmitted at a controlled rate:

30–50 Hz

This provides smooth control while preventing unnecessary traffic.

Commands are sent continuously even when joystick position is unchanged.

This maintains the heartbeat used by the watchdog.

⸻

15. Testing Philosophy

Testing focuses on behavioral consistency, not speed accuracy.

Key tests include:
	•	forward motion
	•	reverse motion
	•	turning while moving
	•	pivot turns
	•	ramp smoothness
	•	trim calibration
	•	command timeout stopping
	•	emergency stop reliability

Because the system is open-loop, the goal is predictable manual control, not precise motion tracking.

⸻

16. Future Expansion: Closed-Loop Control

Future versions may add encoders to enable closed-loop speed control.

That upgrade would allow the system to:
	•	measure track speed
	•	compute speed error
	•	apply PID control
	•	regulate motor output

The architecture is intentionally designed so this capability can be added without redesigning the entire system.

Another possible future improvement is battery voltage compensation. As battery voltage drops during discharge, the same PWM duty cycle produces less motor torque. Scaling commands by a factor proportional to `nominal_voltage / measured_voltage` can keep the robot's response consistent as the battery depletes.

⸻

17. Alternative Control Interfaces

Future control sources may include:
	•	physical joystick
	•	Bluetooth controller
	•	gamepad
	•	autonomous navigation

All interfaces must generate the same (v, w) motion intent.

They must feed the same motion pipeline.

⸻

18. Runtime Ownership

The runtime ownership model is:

Component	Responsibility
UI	joystick input
transport	message reception
command state	latest desired motion
control loop	actuation timing
mixer	differential drive conversion
conditioning	smoothing and shaping
motor layer	hardware signals
safety	stop authority


⸻

19. Operational Flow

Normal operation:
	1.	user moves joystick
	2.	UI computes (v, w)
	3.	commands streamed via WebSocket
	4.	ESP32 receives packet
	5.	shared command state updated
	6.	control loop executes
	7.	safety checks performed
	8.	mixer computes track commands
	9.	conditioning shapes commands
	10.	motor layer outputs PWM
	11.	robot moves

Loss of commands:
	•	watchdog expires
	•	motors stop

Emergency stop:
	•	safety latch activates
	•	outputs remain disabled

⸻

20. Architectural Goals

The system is designed to be:
	•	simple
	•	robust
	•	deterministic
	•	safe
	•	extensible

Even without encoders, the architecture avoids crude designs such as:
	•	direct PWM control from the UI
	•	motor updates inside WebSocket callbacks
	•	lack of safety timeout
	•	lack of control loop
	•	mixing UI logic with motor logic

⸻

Product Backlog

⸻

Epic 1 — Motion Control Architecture

Story 1.1 — Differential Drive Mixer

Implement conversion from (v, w) motion intent to left/right drive commands.

Tasks:
	•	implement mixing equations
	•	normalize output range
	•	add steering sensitivity parameter
	•	test mixed forward/turn behavior

⸻

Story 1.2 — Motion Conditioning Pipeline

Implement the full open-loop conditioning pipeline used before motor output.

Tasks:
	•	implement input deadband filtering
	•	implement expo input shaping
	•	implement speed-based turn attenuation
	•	implement center/diff decomposition
	•	implement center slew limiting
	•	implement diff slew limiting
	•	reconstruct left/right commands after conditioning
	•	normalize outputs after reconstruction if needed

⸻

Story 1.3 — Minimum Effective PWM Mapping

Implement mapping from normalized motor commands to minimum usable PWM output.

Tasks:
	•	define deadband threshold behavior
	•	implement remap from command magnitude to PWM magnitude
	•	support separate min_pwm_left and min_pwm_right
	•	verify both motors reliably start moving above threshold

⸻

Story 1.4 — Motor Output Layer

Implement hardware driver interface.

Tasks:
	•	implement direction control
	•	implement PWM output
	•	create driver abstraction for left and right motors
	•	implement emergency stop override path

⸻

Epic 2 — Command Transport

Story 2.1 — WebSocket Server

Tasks:
	•	implement WebSocket endpoint
	•	receive motion commands
	•	validate message format
	•	update shared command state

⸻

Story 2.2 — Command Streaming Protocol

Tasks:
	•	define command message structure
	•	carry normalized v and w values
	•	support emergency stop message or flag
	•	track last command timestamp for heartbeat purposes

⸻

Epic 3 — Control Loop

Story 3.1 — Periodic Control Loop

Tasks:
	•	implement fixed-rate loop
	•	read latest command
	•	run the full conditioning pipeline in loop context
	•	update motor outputs only from the control loop

⸻

Story 3.2 — Runtime State Ownership

Tasks:
	•	keep network callbacks limited to updating shared state
	•	prevent direct motor writes from transport callbacks
	•	store latest valid command only
	•	define clear ownership between command reception and actuation

⸻

Epic 4 — Safety System

Story 4.1 — Command Timeout Watchdog

Tasks:
	•	monitor command timestamps
	•	stop motors if timeout expires
	•	ensure timeout logic depends on heartbeat freshness, not only socket state

⸻

Story 4.2 — Emergency Stop

Tasks:
	•	implement E-stop command
	•	latch stop state
	•	add explicit clear mechanism
	•	ensure safety override bypasses normal smoothing logic

⸻

Story 4.3 — Startup Safety

Tasks:
	•	initialize motors disabled
	•	require valid command before enabling motion
	•	ensure reconnect does not immediately replay stale motion

⸻

Epic 5 — Web UI

Story 5.1 — Virtual Joystick

Tasks:
	•	implement joystick component
	•	map axes to (v, w)
	•	normalize input values
	•	display current command values

⸻

Story 5.2 — Command Streaming

Tasks:
	•	send commands at fixed rate
	•	handle reconnection
	•	reset joystick on disconnect
	•	resume heartbeat streaming cleanly after reconnect

⸻

Story 5.3 — Emergency Stop UI

Tasks:
	•	add E-stop button
	•	send E-stop command
	•	show latched safety state if available

⸻

Epic 6 — Calibration and Tuning

Story 6.1 — Trim Calibration

Tasks:
	•	implement left/right trim parameters
	•	adjust straight-line behavior during testing
	•	document default trim values

⸻

Story 6.2 — Input Shaping Calibration

Tasks:
	•	tune deadband threshold
	•	tune expo factor
	•	tune turn attenuation behavior
	•	validate controllability near stick center

⸻

Story 6.3 — Slew Limit Calibration

Tasks:
	•	tune center acceleration limit
	•	tune center deceleration limit
	•	tune diff limit
	•	verify the robot does not snap violently into turns

⸻

Story 6.4 — Motor Threshold Calibration

Tasks:
	•	determine minimum effective PWM for left motor
	•	determine minimum effective PWM for right motor
	•	verify low-speed motion is reliable on the real chassis

⸻

Final Result

This open-loop architecture provides a stable, safe, and extensible control system for a tracked robot using DC motors without encoders.

It prioritizes:
	•	clean architecture
	•	smooth manual control
	•	reliable safety mechanisms
	•	future expandability

while honestly acknowledging the physical limitations of open-loop drive systems.

---

Appendix A — Motion Conditioning Algorithms (Implementation Reference)

This appendix provides an implementation-oriented description of the motion conditioning algorithms used by the architecture. The main architecture section already defines the pipeline conceptually; this appendix documents the exact formulas and behavioral reasoning so firmware implementation can follow directly.

The algorithms below correspond to the Motion Conditioning pipeline described in **Section 10** of the architecture.

⸻

A.1 Motion Conditioning Pipeline

The motion conditioning layer transforms raw motion intent into stable motor commands suitable for real hardware.

Because the robot operates open-loop without encoders, the system cannot correct errors through feedback control. Instead, this layer prevents unstable behavior by carefully shaping commands before they reach the motors.

The conditioning pipeline performs the following steps in sequence:

(v, w) joystick intent
      ↓
deadband filtering
      ↓
expo input shaping
      ↓
speed-based turn attenuation
      ↓
differential mixing
      ↓
center/diff decomposition
      ↓
center slew limiting
      ↓
diff slew limiting
      ↓
left/right reconstruction
      ↓
minimum effective PWM mapping
      ↓
motor output

Each stage exists to solve a specific physical problem present in open-loop robots.

⸻

1. Deadband Filtering

Real joysticks and touch interfaces rarely produce a perfect zero signal.

Small floating-point values near zero can cause motors to creep unintentionally.

Deadband removes this noise.

Deadband rule

If:

|x| < deadband_threshold

then:

x = 0

Example threshold:

deadband = 0.05

Applied to both motion axes:

v = deadband(v)
w = deadband(w)

This ensures the robot remains completely still when the joystick is near center.

⸻

2. Exponential Input Shaping (Expo)

Linear joystick mapping produces overly sensitive control near the center.

To improve precision, joystick inputs are reshaped using a cubic exponential response curve.

Formula:

y = (1-e)x + ex^3

Where:

x = raw joystick value
e = expo factor

Typical values:

expo = 0.4 – 0.6

Properties:
	•	small stick movements become very gentle
	•	large stick movements still reach full output
	•	improves low-speed control dramatically

Applied to both axes:

v = expo(v)
w = expo(w)


⸻

3. Speed-Based Turn Attenuation

When the robot is moving quickly, turning commands should be reduced to prevent instability.

Turning authority is scaled based on forward speed.

Formula:

Where `k` is a configurable attenuation factor (typically **0.7–0.8**). Using `k < 1` guarantees that the robot always retains some steering authority even when the throttle is fully forward.

w' = w (1 - k|v|)

Behavior:

Forward Speed	Turn Authority
v = 0	full turning
v = 0.5	reduced turning
v = 1	minimal turning (with some authority retained)

This prevents aggressive turns while moving fast and makes the robot much easier to drive straight.

Implementation:

w = w * (1 - k * abs(v))


3a. Low‑Speed Steering Boost (Optional Refinement)

Tracked robots often struggle to initiate turning when moving very slowly because both tracks are commanded with nearly identical PWM values and static friction prevents differential motion.

To improve controllability near zero speed, a small steering boost can optionally be applied when forward velocity is very low.

Conceptually:

```
if |v| < v_turn_boost_threshold:
    w = w * (1 + turn_boost_factor)
```

Where:

- `v_turn_boost_threshold` defines the low‑speed region (example: `0.2`)
- `turn_boost_factor` increases steering authority slightly (example: `0.2 – 0.4`)

Example parameters:

```
v_turn_boost_threshold = 0.2
turn_boost_factor      = 0.3
```

Behavior:

- when the robot is nearly stationary, steering commands are slightly amplified
- once forward speed increases beyond the threshold, the boost disappears

This helps the robot initiate pivot turns and tight maneuvers at low speeds without affecting stability at higher speeds.

This refinement is optional but **highly recommended for tracked robots**. Static friction at very low speed often prevents one track from beginning to move, making steering feel unresponsive when starting a turn from near standstill. The boost helps the robot initiate pivot turns and tight maneuvers smoothly.

⸻

4. Differential Mixing

After shaping, the system converts (v, w) motion intent into left and right drive commands.

left = v - w

right = v + w

left = v-w,\ right = v+w

These values represent normalized motor effort commands in the range:

[-1.0 , +1.0]

If the magnitude exceeds this range, the values are normalized while preserving their ratio.

Reference implementation:

```
max_mag = max(abs(left), abs(right))

if max_mag > 1.0:
    scale = 1.0 / max_mag
    left  = left  * scale
    right = right * scale
```

This prevents clipping when forward motion and turning are combined.

⸻

5. Center / Differential Decomposition

Instead of directly slew-limiting the left and right commands, the system converts them into center drive and turn difference.

Formulas:

c = \frac{left + right}{2}

d = \frac{right - left}{2}

c = \frac{left+right}{2},\ d = \frac{right-left}{2}

Meaning:

c = forward/backward thrust
d = turning intensity

Separating these components allows the robot to control acceleration and turn buildup independently.

⸻

6. Center Slew Limiting (Acceleration Control)

The center component controls overall robot acceleration.

Acceleration is limited to prevent jerky motion and electrical spikes.

If the target center value is larger than the current value, acceleration is limited by:

center_accel_limit

If the target center value is smaller, deceleration uses:

center_decel_limit

Typical values:

center_accel_limit = 0.02 per tick
center_decel_limit = 0.05 per tick

This produces smooth starts and controlled braking.

Typical implementation pattern:

```
delta = target - current
current = current + clamp(delta, -limit, +limit)
```

Note: `current` (the previous center value) must be stored as a persistent variable between control-loop ticks so the slew limiter can accumulate gradual motion over time.

Where `limit` represents either the acceleration or deceleration limit depending on the direction of change.

⸻

7. Differential Slew Limiting (Turn Stabilization)

The differential component controls how strongly the robot turns.

Rapid changes in differential command cause sudden track imbalance.

Therefore, differential commands are limited using:

diff_limit

Example:

diff_limit = 0.03 per tick

Implementation pattern:

```
delta = target_d - current_d
current_d = current_d + clamp(delta, -diff_limit, +diff_limit)
```

Note: `current_d` must also persist between control-loop iterations; it represents the previously applied differential value and is required for proper rate limiting.

This prevents the robot from snapping into sudden turns.

Turning builds progressively, which improves stability and reduces drivetrain stress.

⸻

8. Reconstruct Left/Right Commands

After slew limiting, the system reconstructs the track commands.

left = c - d

right = c + d

Commands are normalized if necessary.

⸻


9. Minimum Effective PWM Mapping

Small PWM values often fail to move a DC motor due to friction and gearbox resistance.

To ensure reliable motion, commands above deadband are remapped to a minimum effective PWM.

Example:

deadband = 0.05
min_pwm  = 0.20

Mapping rule:

```
if |cmd| <= deadband → output = 0
if |cmd| > deadband → remap magnitude to [min_pwm , 1.0]
```

A common implementation performs the remapping while preserving command direction and ensuring the response is **continuous at the deadband boundary**.

Instead of using `|cmd|` directly, the magnitude is first shifted so that the mapping begins exactly at the deadband threshold:

```
normalized = (|cmd| - deadband) / (1.0 - deadband)
PWM_out = sign(cmd) * (min_pwm + (1.0 - min_pwm) * normalized)
```

Where:

- `cmd` is the normalized motor command in the range `[-1.0 , 1.0]`
- `deadband` is the deadband threshold used earlier in the pipeline
- `min_pwm` is the minimum effective PWM that reliably starts the motor
- `normalized` rescales the command magnitude so that `deadband → 0` and `1.0 → 1`
- `sign(cmd)` preserves motor direction

This guarantees that:

```
|cmd| = deadband → PWM_out = min_pwm
|cmd| = 1.0      → PWM_out = 1.0
```

This produces a smooth and physically meaningful mapping where the PWM output increases gradually from the minimum effective motor power.

Because motors often differ, separate thresholds may be used:

min_pwm_left
min_pwm_right


⸻

10. Final Motor Output

The motor layer converts normalized commands into hardware signals.

Each command is interpreted as:

sign      → motor direction
magnitude → PWM duty cycle

Example:

left_cmd = -0.6
direction = reverse
PWM = 60%

This signal is then applied to the motor driver hardware.

⸻

Summary

The motion conditioning layer exists to make an open-loop drivetrain behave predictably despite lacking feedback sensors.

The complete pipeline:

Joystick Input
      ↓
Deadband Filtering
      ↓
Expo Input Shaping
      ↓
Speed-Based Turn Attenuation
      ↓
Differential Mixing
      ↓
Center/Diff Decomposition
      ↓
Center Slew Limiting
      ↓
Diff Slew Limiting
      ↓
Left/Right Reconstruction
      ↓
Minimum Effective PWM Mapping
      ↓
Motor Output

This system provides:
	•	smooth acceleration
	•	stable turning
	•	reduced twitchiness
	•	better straight-line control
	•	improved manual drivability

while remaining fully compatible with future upgrades such as encoder-based closed-loop control.

---

Appendix B — Default Parameter Recommendations

This appendix provides a set of **recommended starting parameters** for the open-loop motion conditioning system. These values are not guaranteed to be optimal for every chassis but provide a stable baseline for first bring-up and testing.

All parameters should remain configurable so they can be tuned during real-world testing.

Example baseline parameters:

Control loop

```
control_loop_period_ms = 20
control_loop_rate ≈ 50 Hz
```

Input conditioning

```
deadband = 0.05
expo_factor = 0.5
turn_attenuation_k = 0.8
```

Slew limiting

```
center_accel_limit = 0.02   // per control tick
center_decel_limit = 0.05   // per control tick
diff_limit         = 0.03   // per control tick
```

Motor thresholds

```
min_pwm_left  = 0.20
min_pwm_right = 0.20
```

Safety timing

```
command_timeout_ms = 300
```

- After every parameter change, first re-test straight-line driving and adjust trim if necessary, since trim calibration interacts with most other parameters.
- **deadband** should be large enough to eliminate joystick noise but small enough to preserve fine control.
- **expo_factor** controls low-speed sensitivity. Larger values make the robot gentler near stick center.
- **turn_attenuation_k** determines how much steering authority is reduced at speed.
- **center_accel_limit** should be tuned so the robot accelerates smoothly without feeling sluggish.
- **center_decel_limit** can usually be larger than acceleration to allow stronger braking.
- **diff_limit** controls how quickly the robot can enter a turn.
- **min_pwm_left/right** must be determined experimentally for the real motors.

During initial testing it is recommended to tune parameters in the following order:

1. minimum effective PWM
2. deadband
3. expo factor
4. center acceleration
5. diff limit
6. turn attenuation

These parameters form the practical tuning interface for the open-loop drivetrain.

Parameter        Typical Range
--------------------------------
deadband         0.03 – 0.08
expo_factor      0.3 – 0.7
turn_k           0.6 – 0.9
center_accel     0.01 – 0.04
diff_limit       0.02 – 0.05
min_pwm          0.15 – 0.30

---