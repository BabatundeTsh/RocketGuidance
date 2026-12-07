# RocketGuidance

<div align="center">
  
# RocketGuidance


[![Version](https://img.shields.io/badge/version-1.0.2-blue.svg)](https://github.com/BabatundeTsh/RocketGuidance)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Author](https://img.shields.io/badge/author-Babatunde%20Tsh-purple.svg)](https://github.com/BabatundeTsh)
[![Arduino](https://img.shields.io/badge/Arduino-MEGA%20%7C%20ESP32%20%7C%20STM32%20%7C%20RP2040-teal.svg)](https://www.arduino.cc)
[![Examples](https://img.shields.io/badge/examples-1-brightgreen.svg)](#-examples)

</div>

# RocketGuidance

A lightweight Arduino library for **active canard stabilization** of model
rockets. It reads angular rates from an **MPU6050** IMU, runs a **dual-axis
PID** controller (pitch + yaw), and drives two servos that deflect canards to
damp out unwanted rotation.

Designed for subsonic amateur rockets with a canard control section, but also
useful as a teaching framework for any rate-damping control loop.

---

## ⚠️ Safety Warning

This is a **control framework**, not a flight-certified flight computer.
Rocket guidance is dangerous. Before you fly:

- **Bench-test servo direction** with the rocket disarmed. If a canard deflects
  *with* the direction of rotation instead of *against* it, the controller will
  amplify divergence and destroy the vehicle. Flip the PID gain sign or swap
  the servo horn.
- **Tune PID gains** on a test stand or in simulation first. Start low.
- **Add launch detection** (acceleration threshold) and **burnout detection**
  before calling `arm()`. Never arm on the pad.
- **Add a hardware watchdog** and an independent servo power cutoff.
- **Comply with all local laws** for model rocketry and guided projectiles.

You are responsible for anything this code does.

---

## Features

- Dual-axis PID rate damping (pitch + yaw) with **integral anti-windup**
- **Derivative on measurement** — no setpoint kick
- Automatic **stationary gyro calibration** with plausibility check
- **`dt` clamping** to survive loop stalls without servo jolts
- **Arm / disarm** state with servo centering on disarm
- Configurable **servo travel limits** (mechanical over-travel protection)
- **IMU-agnostic rate injection** via `setRates()` for bench testing
- Runs at a fixed, configurable loop rate (default **100 Hz**)

---

## Hardware Requirements

| Component | Notes |
| :--- | :--- |
| **MCU** | Any Arduino-compatible board with I²C + 2 PWM pins (AVR, SAMD, ESP32, RP2040 tested) |
| **IMU** | MPU6050 (GY-521 breakout is common) |
| **Servos** | 2× hobby servos (metal-gear recommended), rated for your canard torque |
| **Power** | **Separate 5 V supply for servos** — do *not* power servos from the MCU regulator |

### Default wiring (ESP32)

| Signal | Pin |
| :--- | :--- |
| MPU6050 SDA | GPIO 21 (default `Wire`) |
| MPU6050 SCL | GPIO 22 (default `Wire`) |
| MPU6050 VCC | 3.3 V |
| MPU6050 GND | GND |
| Pitch servo signal | GPIO 18 |
| Yaw servo signal | GPIO 19 |
| Servo V+ | **External 5 V** |
| Servo GND | Common ground with MCU |

> On an Arduino Uno/Nano the default I²C pins are A4 (SDA) / A5 (SCL) and any
> two PWM-capable pins can be used for the servos. Adjust `Config` accordingly.

### Axis convention

The library assumes the MPU6050 is mounted so that:

- **X axis** → along the rocket's longitudinal (roll) axis
- **Y axis** → pitch axis (lateral)
- **Z axis** → yaw axis (lateral, orthogonal to Y)

If your sensor is rotated, swap `g.gyro.y` and `g.gyro.z` in
`RocketGuidance::readRates()` and `calibrateGyro()`.

---

## Installation

### Arduino IDE (recommended)

1. Download or clone this repository.
2. Copy the whole `RocketGuidance/` folder into your Arduino `libraries/` directory:

   - **Windows:** `Documents\Arduino\libraries\`
   - **macOS:** `~/Documents/Arduino/libraries/`
   - **Linux:** `~/Arduino/libraries/`

3. Restart the Arduino IDE.
4. Install the dependencies via **Tools → Manage Libraries**:
   - **Adafruit MPU6050**
   - **Adafruit Unified Sensor**
5. Open **File → Examples → RocketGuidance → RocketGuidanceExample**.

### PlatformIO

Add to `platformio.ini`:

```ini
lib_deps =
    adafruit/Adafruit MPU6050@^2.2.6
    adafruit/Adafruit Unified Sensor@^1.1.14
Then clone this repo into lib/RocketGuidance/.

Quick Start
cpp
#include <RocketGuidance.h>

RocketGuidance guidance;

void setup() {
    Serial.begin(115200);
    delay(1000);                     // let serial monitor open

    RocketGuidance::Config cfg;      // all fields have defaults
    cfg.pitchServoPin = 18;
    cfg.yawServoPin   = 19;
    cfg.servoRange    = 30;          // ±30° canard travel

    // KEEP THE ROCKET STILL during begin() — it calibrates the gyro
    if (!guidance.begin(cfg)) {
        Serial.println("Init failed");
        while (1);
    }
}

void loop() {
    guidance.update();               // call as fast as possible

    if (Serial.available()) {
        char c = Serial.read();
        if (c == 'a') guidance.arm();
        if (c == 'd') guidance.disarm();
    }
}
begin() prints the measured gyro offsets to Serial — keep the rocket
motionless during the ~1 second calibration, or begin() returns false.

Configuration Reference
All fields are members of RocketGuidance::Config.

Field	Default	Description
kp	1.2	Proportional gain (deg servo per deg/s rate)
ki	0.01	Integral gain
kd	0.4	Derivative gain
pitchServoPin	18	Pitch canard servo pin
yawServoPin	19	Yaw canard servo pin
servoCenter	90	Neutral position (µs-angle)
servoRange	30	Max deflection from center in degrees
integralLimit	20.0	Anti-windup clamp on integral term
updateHz	100	Control loop frequency
imuI2CAddress	0x68	MPU6050 address (use 0x69 if AD0 is high)
calibrationSamples	500	Gyro zero-rate samples (~1 s)
maxCalibrationOffset	20.0	Reject calibration if offset exceeds this (deg/s)
maxDtFactor	3.0	Reject loop cycles longer than maxDtFactor × nominal period
API
bool begin(const Config& cfg)
Initializes servos, MPU6050, and runs gyro calibration. Returns false on
I²C failure, invalid config, or bad calibration offset. The rocket must be
stationary.

void update()
Must be called continuously from loop(). Reads the IMU, runs the PID loop at
the configured rate, and writes the servos. Does nothing to the servos if
disarmed.

void arm() / void disarm()
Enables / disables canard control. disarm() centers both servos and resets
the integrators. arm() refreshes the rate estimate first to avoid a
derivative kick.

bool isArmed() const
Returns the current armed state.

void setRates(float pitchRate, float yawRate)
Injects external rates (deg/s) into the controller. Useful for unit tests or
when using an IMU other than the built-in MPU6050 path.

PID Tuning Guide
The controller is a rate damper — the setpoint is zero rate. For a given
disturbance, the canard deflection that results is what fights it.

Start with kp only (ki = kd = 0). Increase until the vehicle
responds crisply to a hand-imposed rotation, then back off ~30 %.

Add kd to reduce overshoot. Watch for servo jitter — that is noise,
not signal, and means kd is too high or the LPF is too fast.

Add ki last, in tiny steps, to eliminate steady-state bias. Keep
integralLimit small (5–20 is typical) so windup cannot saturate the servo.

Verify direction after every gain change. Bench test with arm() and a
hand twist. If the canard follows the twist instead of opposing it, stop
and fix the sign before flying.

Typical starting point for a 1–2 kg rocket with ~30° canards:
kp = 1.0 – 2.0, ki = 0.005 – 0.02, kd = 0.2 – 0.6.

How It Works
text
              ┌────────────┐   deg/s   ┌──────────┐   deg    ┌─────────┐
 MPU6050 ───▶ │ readRates  │ ────────▶ │ PID × 2  │ ───────▶ │ Servo ×2│
              └────────────┘           └──────────┘          └─────────┘
                                             ▲
                                     pitch & yaw
                                     rate targets = 0
begin() calibrates the gyro bias with the rocket at rest.

update() runs at updateHz. It reads g.gyro.y (pitch) and
g.gyro.z (yaw) from the MPU6050, converts rad/s → deg/s, and subtracts
the stored offsets.

Each axis runs an independent PID against a zero setpoint.

The two outputs are clamped to ±servoRange and added to servoCenter.

The final angles are written to the two servos.

Troubleshooting
Symptom	Likely cause
MPU6050 not found	Wrong imuI2CAddress, SDA/SCL swapped, or no pull-ups
calibration offset out of range	Rocket was moving during begin() — restart on a stable surface
Servos jitter when armed but rocket is still	kd too high, or mechanical vibration reaching the IMU — add foam mounting, lower LPF cutoff
Servos slam to one side the instant you arm	Derivative kick — ensure you flashed the corrected arm() (see changelog)
Servos deflect with the rotation instead of against it	Direction reversed — flip kp/kd sign or swap servo horn
Runs fine on bench, unstable in flight	Gains too high for actual flight dynamics — reduce kp and retune
Changelog
1.0.0
Initial release.

MPU6050 integration with calibration and plausibility check.

arm() refreshes rate estimate to eliminate arming derivative kick.

dt clamp added to prevent integrator/derivative explosions.

updateHz == 0 rejected in begin().

Redundant Wire.begin() removed (handled by Adafruit_MPU6050::begin()).

License
MIT License. See LICENSE for details.

Use at your own risk. No warranty. Not flight-certified.





