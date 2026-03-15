

# Hardware Setup

This document describes the physical hardware platform used by the tracked robot project.

The goal is not to lock the project to a single exact set of components, but to clearly describe the **reference platform**, its **capabilities**, and its **limitations**.

Understanding the hardware constraints is essential for understanding why the software architecture and development phases are designed the way they are.

---

# 1. Reference Hardware Platform

The reference robot platform used throughout the project contains the following major components.

## Microcontroller

Controller: **ESP32**

Responsibilities:

- hosting the Wi‑Fi access point or joining a local network
- serving the browser-based control UI
- maintaining the WebSocket command channel
- executing the real-time control loop
- generating PWM motor signals

Important characteristics:

- dual-core microcontroller
- hardware PWM support
- integrated Wi‑Fi radio
- suitable for medium-rate control loops (tens to hundreds of Hz)

---

## Drive System

Drive configuration: **Differential tracked drive**

The robot uses two independently driven sides.

Left track and right track are powered by separate DC gear motors.

Motion is achieved by varying the relative speeds of the two sides.

Examples:

- both tracks forward → straight motion
- both tracks backward → reverse motion
- tracks opposite directions → rotation in place
- tracks different speeds → curved motion

This drivetrain is the reason the control architecture is built around the `(v, w)` motion model.

---

## Motors

Motor type: **Brushed DC gear motors**

Key properties:

- controlled via PWM duty cycle
- direction controlled via H-bridge driver
- no integrated encoder feedback

Because the motors do **not include encoders**, the initial system operates in **open-loop control**.

This means:

- commanded PWM does not guarantee actual speed
- left and right motors may behave differently
- straight driving may drift

These limitations are intentional in the early phases of the project and will later motivate closed-loop control.

---

## Motor Driver

Motor driver: **H‑bridge motor driver module**

Responsibilities:

- convert low-power MCU signals into motor drive current
- control motor direction
- control motor speed via PWM

Typical control signals per motor:

- direction pin A
- direction pin B
- PWM speed signal

The motor driver forms the interface between the **software control system** and the **physical drivetrain**.

---

## Power System

The robot is powered by a battery pack supplying the motor driver and the ESP32.

Typical configuration:

- battery → motor driver (motor power)
- battery → voltage regulator → ESP32 (logic power)

Power system behavior can influence control performance because:

- battery voltage may drop under load
- motor speed may change with voltage

This is another reason open-loop control cannot guarantee constant speed.

---

# 2. Electrical Interfaces

The ESP32 interacts with the drivetrain through a small number of control signals.

Typical signals include:

Left motor:

- direction pin
- direction pin
- PWM output

Right motor:

- direction pin
- direction pin
- PWM output

Future hardware variants may also include:

- encoder inputs
- current sensing
- battery voltage monitoring

These signals are abstracted by the **motor driver layer** in the software architecture.

---

# 3. Hardware Constraints

Several important limitations arise from the chosen hardware.

These constraints strongly influence the design of the control software.

## No Encoder Feedback

Because the motors lack encoders:

- actual wheel speed cannot be measured
- the controller cannot verify that commands were executed correctly

Consequences:

- straight-line driving may drift
- speed varies with load
- terrain changes affect motion

The early system therefore uses **open-loop effort control**.

Future versions may add encoder feedback for closed-loop control.

---

## Motor Mismatch

Two DC motors are rarely identical in practice.

Possible differences include:

- gearbox friction
- internal motor resistance
- mechanical alignment

These differences often cause the robot to **drift while driving straight**.

This is why the software architecture includes **trim calibration**.

---

## PWM Dead Zone

Many DC motors do not respond to very small PWM duty cycles.

Below a certain threshold:

- the motor does not move
- the command has no visible effect

This behavior is commonly called the **PWM dead zone**.

Software compensation may be introduced during the calibration phase.

---

## Battery Voltage Variation

Battery voltage may decrease during operation.

Lower voltage may cause:

- reduced motor torque
- slower movement

This further illustrates why open-loop PWM commands cannot guarantee consistent motion.

---

# 4. Future Hardware Upgrades

The architecture of the software platform anticipates several possible hardware improvements.

Examples include:

## Encoder Motors

Replacing the motors with encoder-equipped gear motors enables:

- measurement of wheel speed
- closed-loop speed regulation
- more precise motion control

This upgrade corresponds to the **closed-loop phase** of the development roadmap.

---

## Additional Sensors

Possible sensor additions include:

- IMU (inertial measurement unit)
- wheel encoders
- current sensors
- battery voltage monitoring

These sensors can expand the system toward more advanced robotics capabilities.

---

# 5. Relationship to the Software Architecture

The hardware platform directly influences several architectural decisions.

Examples:

Open-loop motors → motion conditioning pipeline

Motor mismatch → trim calibration infrastructure

Network control → watchdog safety mechanism

Possible encoder upgrade → architecture designed for closed-loop extension

The hardware limitations therefore help motivate many of the design decisions explained in the architecture and development roadmap documents.