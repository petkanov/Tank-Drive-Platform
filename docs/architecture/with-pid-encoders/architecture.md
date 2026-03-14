Below is the consolidated system summary for the tracked robot control project. It intentionally avoids repeating the backlog and avoids redrawing diagrams. The goal is to capture the architecture, runtime behavior, design decisions, best practices, and the reasoning behind them in enough detail that another model or another future conversation can pick up the project without losing the plot.

⸻

Comprehensive System Summary

Tracked Robot Drive System (Proof-of-Concept)

This project is a proof-of-concept tracked robot built around an ESP32, two DC motors, and external motor drivers. The robot uses a differential-drive tracked chassis, meaning motion is achieved by independently controlling the left and right tracks. The control system is intended to be clean, modular, professional, and future-ready rather than a pile of direct button-to-motor hacks.

The central design idea is that the robot should not be controlled as a set of crude directional commands like “forward,” “backward,” “left,” and “right.” That approach works for a toy demo, but it produces clumsy behavior, poor extensibility, and ugly code. Instead, the robot should be controlled in terms of motion intent. That means the control system should think in terms of:
	•	linear velocity (v) — how much the robot should move forward or backward
	•	angular velocity (w) — how much the robot should turn left or right

Everything downstream flows from that.

This is the conceptual foundation of the entire architecture.

⸻

1. Differential Drive as the Core Motion Model

A tracked robot with two drive sides is a classic differential drive platform. The left and right tracks do not steer like car wheels. The robot turns by changing the relative speed of the tracks.

The core mixing equations are:
	•	left = v - w
	•	right = v + w

That is the whole motion model in one line. It gives all required behaviors naturally:
	•	if w = 0 and v > 0, both tracks move forward equally → straight forward
	•	if w = 0 and v < 0, both tracks move backward equally → straight backward
	•	if v = 0 and w ≠ 0, one track goes forward and the other backward → rotate in place
	•	if both v and w are nonzero, one track becomes faster and the other slower → curved movement while turning

This is important because the desired behavior is not “stop and pivot, then move again.” The robot should be capable of turning while moving, and the mixing model gives that automatically.

A critical insight here is that turning should generally not be implemented as “keep one side fixed and only speed up the other.” That can work in specific cases, but it produces asymmetric and less predictable behavior. The better approach is to derive both track commands from the same v and w command pair.

⸻

2. The Correct Control Abstraction: Motion Intent, Not Motor Commands

One of the most important architectural decisions is that the user interface and any future control source should express commands in terms of desired motion, not raw motor output. The UI should not send “left motor 72, right motor 91” or “set PWM X to this value.” That would leak drivetrain details into the control source and make the entire system brittle.

The correct model is:
	•	the control source sends normalized motion intent (v, w)
	•	the robot firmware interprets that intent
	•	the firmware decides how that should map to left/right track commands
	•	the firmware applies all safety, conditioning, and hardware-specific logic

This is the professional separation of concerns.

It matters because future control sources are already anticipated:
	•	browser-based virtual joystick
	•	future physical joystick
	•	possible gamepad
	•	Bluetooth interface
	•	future autonomous controller

All of those should be able to feed the same motion command model. If the browser UI starts doing too much of the robot’s thinking, future interfaces will either duplicate logic or bypass architecture entirely. That is how systems become garbage.

So the firm decision is:
	•	UI provides raw normalized motion intent
	•	firmware owns authoritative command shaping and execution

⸻

3. Why the System Must Be Layered

The system was deliberately designed as a layered control pipeline rather than a mess of direct couplings. This matters because robotics code becomes unmaintainable very quickly if input, safety, control logic, and motor output are blended together in callbacks.

The major conceptual layers are:
	1.	Input / UI layer
Produces normalized joystick input and converts it to v and w.
	2.	Command transport / reception layer
Moves those commands from browser to ESP32 over WebSocket.
	3.	Shared motion command state
Stores the latest valid desired motion for the robot.
	4.	Periodic control loop
Runs at a fixed cadence and owns the real control pipeline.
	5.	Differential mixer
Converts v, w to left/right track targets.
	6.	Motion conditioning
Applies ramping, braking, limits, filtering, and trim compensation.
	7.	Motor driver control
Converts signed left/right commands into direction pins and PWM outputs.
	8.	Safety / fail-safe
Can override everything and force zero motion immediately.

That layering is not academic fluff. It is what keeps real-time systems sane.

⸻

4. Why a Virtual Joystick Was Chosen Over Buttons

The chosen UX is a virtual joystick in a browser UI served by the ESP32. This was selected over button-based control because button-based direction input is a crude and clumsy control scheme. It typically leads to code that says things like:
	•	if up pressed, set both motors forward
	•	if left pressed, reduce one motor
	•	if right pressed, increase another motor
	•	if two buttons pressed, do some hardcoded special case

That works, but it feels amateur and scales badly.

A joystick-based interface is better because it naturally maps to the motion model:
	•	vertical axis controls forward/backward intent (v)
	•	horizontal axis controls turning intent (w)

This matches how future physical joysticks or gamepads would behave, which means the mental model stays consistent across interfaces. Someone who later uses a real joystick should feel the same control semantics as in the browser UI.

The browser UI should:
	•	be mobile-friendly
	•	allow touch-based control
	•	continuously stream commands at a controlled rate
	•	show connection status
	•	show current command values
	•	include an emergency stop control
	•	reset the joystick to neutral on connection loss

That last one is important. If the connection drops while the joystick is visually held forward, reconnecting and instantly resending the same command could make the robot lurch unexpectedly. Neutral reset on disconnect is safer and less dumb.

⸻

5. The Communication Model: WebSocket Over Wi-Fi

The robot is controlled over Wi-Fi using a WebSocket connection between the browser UI and the ESP32. WebSocket is used because it supports low-latency bidirectional communication without repeated HTTP request overhead.

However, the system is not designed under the fantasy that Wi-Fi is always stable. ESP32 Wi-Fi and browser-based control are absolutely capable of brief dropouts, disconnects, reconnections, background tab suspensions, and other annoying real-world behavior. Because of that, communication reliability is treated as an explicit concern.

The transport layer is responsible for:
	•	defining the control message format
	•	receiving messages in real time
	•	validating incoming data
	•	updating heartbeat timing on valid messages
	•	recognizing emergency stop messages
	•	reacting to connection events

The message format is conceptually small and focused. At minimum, it includes:
	•	motion command data (v, w)
	•	some timestamp or sequence information if desired
	•	emergency stop command type or flag

A key design choice is that the command stream serves two roles simultaneously:
	1.	it carries desired motion
	2.	it acts as a heartbeat proving the controller is still alive

That means the UI should not only send commands “when movement changes.” It should stream them continuously at a fixed rate, even if the joystick is being held steady. This allows the firmware to detect loss of control authority by monitoring time since last valid packet.

⸻

6. The Shared Motion Command State

Incoming valid commands should not directly drive motors from the network callback path. That is a bad design because network event timing is irregular and callback code should stay lightweight.

Instead, the receiver updates a shared latest-command state. This is conceptually the robot’s current desired motion. It contains:
	•	v
	•	w
	•	timestamp of reception
	•	validity status

Only the most recent valid command matters. Old commands should not be queued like tasks in a work queue. This is real-time control, not bookkeeping. If the user moves the joystick three times in half a second, the robot should care about the latest intent, not replay the stale ones like a bureaucrat following outdated paperwork.

This “latest desired command” model is a major best-practice point.

⸻

7. The Periodic Control Loop Is the Spine of the System

One of the biggest architectural refinements made during the discussion was recognizing that the control loop must be a first-class runtime element, not an implied detail.

The system should have a fixed-rate periodic control loop running on the ESP32. This loop is the only thing that should own motor output updates. It should execute at a regular interval such as every 10–20 ms, depending on tuning.

This control loop does the following every tick:
	1.	checks safety state and timeout status
	2.	reads the latest shared motion command
	3.	performs mixing
	4.	applies motion conditioning
	5.	converts conditioned commands to motor outputs
	6.	updates the motor drivers

This separation is important because:
	•	network packet arrival timing is irregular
	•	motor control should be regular and deterministic
	•	ramping and filtering depend on stable timing
	•	debugging becomes easier
	•	later closed-loop control becomes easier to add

Without this control loop, it is tempting to let WebSocket receive callbacks directly update motor PWM. That would work for a crude prototype, but it is the wrong architecture for anything you want to extend or trust.

So the control loop is the thing that “owns” actuation. Network reception only updates desired state.

⸻

8. Differential Mixing Details

The differential drive mixer takes v and w and computes target left and right track values. This part is conceptually simple, but still deserves care.

The mixer must:
	•	compute left = v - w
	•	compute right = v + w
	•	normalize or scale outputs so they stay within allowed ranges
	•	support turn sensitivity tuning
	•	optionally support a steering response curve

Normalization matters because combined forward and turn commands can exceed the intended command range. For example, if both v and w are high, one side may mathematically exceed the allowed maximum. A good mixer preserves the ratio as much as possible while keeping both outputs within legal limits.

Turn sensitivity is useful because different track bases, motor power, and driver behavior can make turning feel too twitchy or too sluggish. Optional steering curves can later make center-stick behavior gentler while preserving maximum turn authority at larger stick deflection.

⸻

9. Motion Conditioning: Where Raw Targets Become Usable Commands

Raw left/right target values from the mixer should not go straight to the motor driver layer. That would produce a harsh, jerky machine that stresses the drivetrain and behaves badly.

Instead, they pass through a motion conditioning layer. This layer applies practical control shaping to make the robot behave like a real controlled machine instead of an angry shopping cart.

The conditioning layer includes:

Acceleration ramping

This limits how quickly motor commands can increase from one control cycle to the next. Without this, going from zero to full throttle instantly can:
	•	jerk the chassis
	•	induce track slip
	•	stress gears and couplers
	•	cause power dips or brownouts
	•	make control feel cheap

Braking / deceleration handling

Stopping and reversing also need shaping. The system should not always slam instantly from one command to another unless safety requires it.

Maximum speed limiting

The system should allow a configurable cap on track speed so testing can be done safely and so the robot remains manageable.

Output filtering

Minor jitter from input updates or calculations can produce twitchy PWM updates. Some smoothing helps reduce command chatter.

Drivetrain trim compensation

This became an important practical refinement. On tracked platforms, perfect straight tracking is rare because:
	•	motors differ
	•	gearboxes differ
	•	friction differs
	•	track tension differs
	•	weight distribution is imperfect

So left/right trim compensation should be treated as required infrastructure, not a nice-to-have afterthought. The implementation can default to neutral calibration, but it should be there from the start.

This is where you compensate for the fact that real hardware is not mathematically perfect.

⸻

10. Deadband and Scaling Belong in Firmware

A specific design issue was called out: deadband and scaling need a clear ownership decision, or debugging will become miserable.

The conclusion is:
	•	firmware should be the authoritative owner of deadband and scaling
	•	UI may display or preview values, but the robot firmware decides what counts as valid usable input

Deadband

Deadband suppresses tiny command values near zero to prevent joystick noise or floating-point fuzz from causing the robot to creep. This is especially important if the joystick doesn’t perfectly center at exact zero.

Scaling

Scaling maps normalized UI input into the internal range used by the robot’s motion pipeline.

If deadband or scaling were implemented in both UI and firmware, you would quickly end up debugging “why does the robot feel unresponsive near center” or “why is the turn rate smaller than expected” without knowing which layer is responsible. That is needless pain.

Since the system is meant to support multiple future input sources, authoritative shaping belongs in firmware.

⸻

11. Motor Driver Control Layer

After conditioning, the robot has signed left and right track commands. These are still logical commands, not yet hardware signals.

The motor control layer converts each signed command into:
	•	direction state (forward or reverse)
	•	PWM magnitude

This is a clean abstraction:
	•	sign determines direction
	•	absolute value determines speed

The motor control layer then drives the actual motor driver hardware using direction pins and PWM outputs. It should also support immediate stop logic, because safety needs a direct way to force outputs to zero.

The important architectural point is that this layer should not make higher-level decisions about motion. It should just convert already-decided track commands into hardware actuation.

⸻

12. Safety and Fail-Safe Behavior

Safety is not a minor add-on. It is a primary control path.

The robot must stop reliably when:
	•	command packets stop arriving
	•	connection is lost but the socket state is misleading
	•	an emergency stop is triggered
	•	startup state is not yet safe
	•	invalid command state occurs

The critical safety behavior is based on time since last valid command, not just whether a WebSocket appears connected. This matters because sockets can remain technically open while command flow is broken due to browser issues, JavaScript crashes, Wi-Fi weirdness, or stalled logic.

So the watchdog logic should track the timestamp of the last valid received control packet.

Command timeout watchdog

If the command stream has not been refreshed within the allowed timeout, the robot must stop.

Emergency stop latch

Emergency stop should latch. Once active, it should keep outputs disabled until explicitly cleared. It should not clear itself just because a new command packet arrives a fraction of a second later.

Startup safety state

At boot, the robot should come up in a safe disabled state. It should not assume full trust in immediately executing whatever happens to appear.

Safety override path

Safety must have the authority to force zero motor commands regardless of what the rest of the control pipeline is doing. It should not politely negotiate with ramping logic or wait for smoothing to finish. If safety says stop, the robot stops.

That hard override behavior is essential.

⸻

13. Wi-Fi Reliability and Reconnection

A significant improvement made late in the discussion was recognizing that Wi-Fi reliability had to be made explicit in the design, not assumed away.

The system must handle:
	•	WebSocket disconnections
	•	automatic reconnect attempts
	•	UI state changes during disconnect
	•	reconnect backoff
	•	prevention of command flooding on reconnect
	•	internal reset or neutral behavior during control resumption

This matters because ESP32 Wi-Fi plus mobile browser control is not a laboratory-grade deterministic link. It will occasionally act like itself.

The UI side should:
	•	detect disconnected / reconnecting / connected states
	•	automatically attempt reconnection
	•	avoid hammering reconnect attempts in a tight loop if the robot is unavailable
	•	reset joystick state to neutral on connection loss
	•	resume command streaming correctly after reconnect
	•	avoid resending a flood of stale commands

The ESP32 side should:
	•	handle client reconnection events
	•	reset internal command assumptions as needed when a client reconnects
	•	continue relying on heartbeat timing for actual motion safety

This is transport reliability, separate from the safety stop logic, though they interact in practice.

⸻

14. Continuous Streaming and Rate Limiting

The command stream should run at a fixed controlled rate such as around 30–50 Hz. This is fast enough for smooth user control and slow enough to avoid pointless traffic spikes.

The UI should not send a message for every tiny browser touch event with no rate control, because that can produce absurd update rates and unnecessary ESP32 processing overhead. A measured transmission interval is better.

This means the browser UI effectively operates as a small loop:
	•	sample joystick position
	•	compute normalized v, w
	•	send at controlled frequency

Again, these packets are not just “new commands.” They are also heartbeat keepalives for the watchdog logic.

⸻

15. Testing Philosophy

Hardware integration and testing were recognized as a real engineering activity, not something to hand-wave. This matters because real behavior exposes problems that architecture diagrams do not.

Testing should cover:
	•	individual motor behavior
	•	correct direction mapping
	•	forward and reverse motion
	•	turning while moving
	•	pivot and spin turns
	•	ramping effectiveness
	•	speed limiting
	•	trim compensation tuning
	•	watchdog timeout stopping
	•	emergency stop behavior
	•	control loop timing stability
	•	endurance / repeated operation

The point here is that a robot can look elegant in code and still behave terribly on the floor. Testing is where false confidence gets beaten out of the system.

Also, because trim compensation is now treated as required, real-world calibration is expected. The robot will almost certainly need some track-side correction to drive straight reliably.

⸻

16. Future Expansion: Closed-Loop Control

The initial version is open-loop. That means commanded track values are sent to the motors, but there is no feedback confirming the real track speed.

Open-loop is fine for a proof of concept, but it has known limitations:
	•	equal PWM does not mean equal actual speed
	•	battery voltage changes behavior
	•	friction changes behavior
	•	track load changes behavior
	•	straight driving drifts

The future path is to add wheel or shaft encoders and move toward closed-loop speed control. That future version would:
	•	measure actual rotational speed
	•	compare actual speed to desired speed
	•	use a PID or similar controller to correct output
	•	feed corrected motor commands into the same control pipeline

The architecture was intentionally designed so this can be added later without rebuilding the world.

A useful mental model introduced during the discussion was:
	•	desired motion — what the user wants
	•	conditioned motion — what the control system is willing to command
	•	actual motion — what the hardware really does

The proof of concept mostly handles the first two. Closed-loop control begins to measure and control the third.

⸻

17. Future Expansion: Alternative Control Interfaces

The architecture is also intended to support future non-browser interfaces. These include:
	•	real physical joystick
	•	gamepad
	•	Bluetooth-based control
	•	autonomous navigation controller

The important rule is that all alternative control inputs should feed the same shared motion command model, not bypass it. They should generate the same v, w style motion intent and let the same firmware pipeline handle execution.

This protects the architecture from fragmentation.

⸻

18. Runtime Ownership: The Most Important Architectural Refinement

The biggest conceptual improvement made during this discussion was shifting from “functional layers on paper” to “who owns what at runtime.”

The critical ownership model is:
	•	the UI owns touch interaction and generation of normalized motion intent
	•	the transport layer owns message reception and validation
	•	the shared command state owns the latest desired motion
	•	the periodic control loop owns actuation timing
	•	the mixer owns left/right conversion
	•	the conditioning layer owns shaping and compensation
	•	the motor layer owns hardware signal generation
	•	the safety layer owns the right to override everything

That ownership model is what makes the design serious rather than decorative.

⸻

19. The Overall Operational Flow

In normal operation, the runtime behavior should look like this in plain English:
	1.	the user moves the virtual joystick in the browser
	2.	the UI converts joystick position into normalized v and w
	3.	the UI streams those commands over WebSocket at a controlled rate
	4.	the ESP32 receives the message
	5.	the receiver validates it and updates the latest-command state
	6.	the receiver refreshes the timestamp of the last valid command
	7.	the periodic control loop wakes up at its fixed interval
	8.	the control loop checks whether the watchdog has expired or E-stop is active
	9.	if safe, it reads the latest desired motion
	10.	it mixes v, w into left/right target speeds
	11.	it applies conditioning: ramping, braking, limits, filtering, trim
	12.	it converts signed track commands into direction + PWM
	13.	it updates motor driver outputs
	14.	the robot moves accordingly

If commands stop arriving:
	•	the watchdog expires
	•	safety forces zero motion
	•	motor outputs are stopped

If emergency stop is triggered:
	•	safety latches the stop state
	•	outputs stay zero until explicitly cleared

If connection drops:
	•	UI transitions to disconnected/reconnecting state
	•	joystick resets to neutral
	•	reconnect logic attempts recovery
	•	robot remains protected by heartbeat timeout logic

That is the intended operational behavior.

⸻

20. What This Project Is Trying to Avoid

A lot of the architecture was shaped by explicitly rejecting the bad version of this project.

The bad version looks like this:
	•	button-based UI
	•	direct motor commands from UI
	•	WebSocket callback directly updates PWM
	•	no control loop
	•	no consistent ownership of scaling/deadband
	•	no trim compensation
	•	no reconnection logic
	•	timeout based on socket state instead of real command heartbeat
	•	no latched E-stop
	•	no separation between desired motion and motor actuation

That kind of system can “work,” but it is clumsy, fragile, and painful to evolve. The entire point of this design is to avoid that trap and build a proper embedded control stack from the start.

⸻

Final Architectural Position

The final system concept is a modular, layered, runtime-disciplined tracked robot control architecture built around differential drive principles and motion-intent control. It is designed to be:
	•	intuitive at the UI level
	•	deterministic at the control-loop level
	•	safe under communication loss
	•	practical for real hardware
	•	extensible for future closed-loop control and alternate input sources

The browser UI provides a virtual joystick and emergency stop. It streams normalized linear and angular motion commands to the ESP32 over WebSocket at a controlled frequency. The ESP32 receives and validates commands, stores the latest desired motion, and refreshes command timing. A fixed-rate periodic control loop then reads the desired command, checks safety conditions, mixes it into left/right track targets, conditions those commands for smooth and stable motion, applies trim compensation, and finally drives the motor drivers using direction and PWM signals. Safety can override everything and stop the robot immediately based on heartbeat timeout, startup state, or latched emergency stop. Wi-Fi reconnection behavior is explicitly handled so the system remains usable under realistic network conditions. The design anticipates future support for encoders, closed-loop control, and additional control interfaces without breaking the core architecture.

That is the system that should be developed.