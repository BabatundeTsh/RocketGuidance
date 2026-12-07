
<div align="center">
  
# RocketGuidance


[![Version](https://img.shields.io/badge/version-1.0.2-blue.svg)](https://github.com/BabatundeTsh/RocketGuidance)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Author](https://img.shields.io/badge/author-Babatunde%20Tsh-purple.svg)](https://github.com/BabatundeTsh)
[![Arduino](https://img.shields.io/badge/Arduino-MEGA%20%7C%20ESP32%20%7C%20STM32%20%7C%20RP2040-teal.svg)](https://www.arduino.cc)
[![Examples](https://img.shields.io/badge/examples-1-brightgreen.svg)](#-examples)

</div>

# RocketGuidance

<div align="center">

**Arduino library for dual-axis PID rate stabilization using MPU6050 and servo-controlled canards.**

[![Version](https://img.shields.io/badge/version-1.0.2-blue.svg)](https://github.com/BabatundeTsh/RocketGuidance)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Author](https://img.shields.io/badge/author-Babatunde%20Tsh-purple.svg)](https://github.com/BabatundeTsh)
[![Arduino](https://img.shields.io/badge/Arduino-MEGA%20%7C%20ESP32%20%7C%20STM32%20%7C%20RP2040-teal.svg)](https://www.arduino.cc)
[![Examples](https://img.shields.io/badge/examples-1-brightgreen.svg)](#examples)

</div>

---

## Overview

RocketGuidance is a lightweight Arduino library for **active canard stabilization** of model rockets.

It interfaces with an **MPU6050 IMU** to measure angular rates, executes a dual-axis PID controller (pitch and yaw), and controls two servos that actuate canards to damp unwanted rotational motion.

Designed for subsonic amateur rockets with a canard control section, the library can also serve as an educational framework for understanding PID-based rate-control systems.

---

## ⚠️ Safety Warning

**This is a control framework, not a flight-certified flight computer.**

Rocket guidance and control systems involve significant safety risks.

Before conducting any testing:

- **Verify servo direction:** Test servo movement with the system disarmed. Incorrect feedback direction can amplify rotational motion rather than oppose it.
- **Tune PID parameters:** Perform controlled bench testing or simulation before any operational use.
- **Implement safety interlocks:** Include appropriate launch-state detection and independent system-enable logic.
- **Add hardware protection:** Use a hardware watchdog and an independent servo power cutoff.
- **Follow regulations:** Comply with all applicable local laws and safety requirements.

You are responsible for the application, testing, and operation of this software.

---

## Features

- Dual-axis PID rate-control architecture (pitch and yaw).
- Integral anti-windup protection.
- Derivative-on-measurement architecture to avoid setpoint kick.
- Automatic stationary gyro calibration.
- Calibration plausibility checking.
- Configurable `dt` clamping for loop timing protection.
- Arm/disarm state management.
- Servo centering when disarmed.
- Configurable servo travel limits.
- IMU-independent rate injection through `setRates()`.
- Configurable control-loop frequency.
- Default control-loop frequency of **100 Hz**.

---

## Hardware Requirements

| Component | Description |
|:---|:---|
| MCU | Arduino-compatible board with I²C and two PWM-capable outputs |
| IMU | MPU6050 (GY-521 breakout module commonly used) |
| Servos | 2 × hobby servos |
| Power Supply | Separate regulated 5 V servo supply |
| Connections | I²C interface and two servo signal outputs |

**Supported platforms:** AVR, SAMD, ESP32, and RP2040.

> **Important:** Do not power the servos directly from the MCU regulator. Use a separate servo power supply with a common ground.

### Default Wiring (ESP32)

| Signal | ESP32 Pin |
|:---|:---|
| MPU6050 SDA | GPIO 21 |
| MPU6050 SCL | GPIO 22 |
| MPU6050 VCC | 3.3 V |
| MPU6050 GND | GND |
| Pitch Servo Signal | GPIO 18 |
| Yaw Servo Signal | GPIO 19 |
| Servo V+ | External 5 V |
| Servo GND | Common GND with MCU |

**Arduino Uno/Nano:**

- SDA: A4
- SCL: A5
- Servo signals: Any two supported PWM output pins.

Adjust the configuration to match your hardware.

### Axis Convention

The library assumes the MPU6050 is mounted with the following orientation:

| MPU6050 Axis | Rocket Axis |
|:---|:---|
| X | Longitudinal axis (roll) |
| Y | Pitch axis |
| Z | Yaw axis |

If your sensor is mounted differently, the axis mapping in the IMU interface must be adapted accordingly.

---

## Installation

### Arduino IDE

1. Download or clone this repository.
2. Copy the complete `RocketGuidance` folder into your Arduino libraries directory.

**Library locations:**

| Operating System | Directory |
|:---|:---|
| Windows | `Documents/Arduino/libraries/` |
| macOS | `~/Documents/Arduino/libraries/` |
| Linux | `~/Arduino/libraries/` |

3. Restart Arduino IDE.
4. Install the following dependencies through **Tools → Manage Libraries**:
   - Adafruit MPU6050
   - Adafruit Unified Sensor
5. Open:

   `File → Examples → RocketGuidance → RocketGuidanceExample`

### PlatformIO

Add the following dependencies to your `platformio.ini`:

```ini
lib_deps =
    adafruit/Adafruit MPU6050@^2.2.6
    adafruit/Adafruit Unified Sensor@^1.1.14
```

Clone this repository into:

```text
lib/RocketGuidance/
```

---

## Quick Start

```cpp
#include <RocketGuidance.h>

RocketGuidance guidance;

void setup() {
    Serial.begin(115200);
    delay(1000);

    RocketGuidance::Config cfg;

    cfg.pitchServoPin = 18;
    cfg.yawServoPin   = 19;
    cfg.servoRange    = 30;

    if (!guidance.begin(cfg)) {
        Serial.println("Initialization failed!");

        while (1);
    }
}

void loop() {
    guidance.update();

    if (Serial.available()) {
        char c = Serial.read();

        if (c == 'a') {
            guidance.arm();
        }

        if (c == 'd') {
            guidance.disarm();
        }
    }
}
```

**Important:** `begin()` initializes the hardware and performs gyro calibration. Keep the IMU stationary during initialization.

---

## Configuration Reference

All configuration parameters are members of `RocketGuidance::Config`.

| Parameter | Default | Description |
|:---|:---|:---|
| `kp` | `1.2` | Proportional gain |
| `ki` | `0.01` | Integral gain |
| `kd` | `0.4` | Derivative gain |
| `pitchServoPin` | `18` | Pitch servo output pin |
| `yawServoPin` | `19` | Yaw servo output pin |
| `servoCenter` | `90` | Neutral servo position |
| `servoRange` | `30` | Maximum servo deflection |
| `integralLimit` | `20.0` | Integral anti-windup limit |
| `updateHz` | `100` | Control-loop frequency |
| `imuI2CAddress` | `0x68` | MPU6050 I²C address |
| `calibrationSamples` | `500` | Number of gyro calibration samples |
| `maxCalibrationOffset` | `20.0` | Maximum accepted gyro offset (deg/s) |
| `maxDtFactor` | `3.0` | Maximum permitted loop-time factor |

**Note:** Use I²C address `0x69` if the MPU6050 AD0 pin is HIGH.

---

## API Reference

### `bool begin(const Config& cfg)`

Initializes the servos, MPU6050, and gyro calibration.

Returns `false` if initialization fails, configuration is invalid, or calibration offsets exceed the configured limits.

### `void update()`

Main control-loop function.

- Reads IMU measurements.
- Calculates angular rates.
- Executes the PID control loop.
- Updates servo positions when armed.

Call continuously from `loop()`.

### `void arm()`

Enables the controller.

Refreshes the rate estimate before enabling control to reduce derivative kick.

### `void disarm()`

Disables the controller.

- Centers both servos.
- Resets PID integrators.

### `bool isArmed() const`

Returns the current armed state.

### `void setRates(float pitchRate, float yawRate)`

Injects external angular-rate measurements in degrees per second.

Useful for testing or integrating alternative IMU sources.

---

## PID Tuning Guide

The controller uses a zero-angular-rate target. Its purpose is to damp unwanted rotational motion.

The PID controller consists of three terms:

| Parameter | Function |
|:---|:---|
| Kp | Proportional response |
| Ki | Integral correction |
| Kd | Derivative damping |

PID tuning should be performed using an appropriate controlled test setup or simulation.

### Initial Configuration

The following values are the library's default starting parameters:

```cpp
kp = 1.2;
ki = 0.01;
kd = 0.4;
```

Actual performance depends on vehicle dynamics, actuator characteristics, sensor noise, and mechanical configuration.

---

## How It Works

### System Architecture

```text
             ┌──────────────┐
             │   MPU6050    │
             │     IMU      │
             └──────┬───────┘
                    │
                    │ Angular Rate
                    │
             ┌──────▼───────┐
             │  readRates() │
             └──────┬───────┘
                    │
             ┌──────▼───────┐
             │  Dual-Axis   │
             │  PID Control │
             └──────┬───────┘
                    │
              ┌─────┴─────┐
              │           │
        ┌─────▼────┐ ┌────▼─────┐
        │ Pitch PID│ │ Yaw PID  │
        └─────┬────┘ └────┬─────┘
              │           │
        ┌─────▼────┐ ┌────▼─────┐
        │  Servo 1 │ │ Servo 2  │
        └──────────┘ └──────────┘
```

### Control Process

1. `begin()` initializes the MPU6050 and performs gyro calibration.
2. `update()` reads the angular-rate measurements.
3. Gyroscope readings are converted from rad/s to deg/s.
4. Calibrated angular-rate measurements are passed to the PID controllers.
5. The PID controllers calculate the corresponding servo commands.
6. Servo outputs are constrained by the configured travel limits.

---

## Troubleshooting

| Symptom | Possible Cause |
|:---|:---|
| MPU6050 not detected | Incorrect I²C address, SDA/SCL wiring, or missing pull-ups |
| Calibration offset out of range | IMU moved during calibration |
| Servo jitter | Excessive derivative gain or mechanical vibration |
| Unexpected servo movement | Incorrect initialization or control configuration |
| Servo direction incorrect | Incorrect sensor-axis mapping or actuator orientation |
| Unstable system response | Controller parameters or mechanical dynamics require further evaluation |

---

## Examples

The library includes an Arduino example:

```text
File → Examples → RocketGuidance → RocketGuidanceExample
```

---

## Changelog

### Version 1.0.0

- Initial library release.
- MPU6050 integration.
- Automatic gyro calibration with plausibility checking.
- Improved arming behavior to reduce derivative kick.
- Added `dt` clamping.
- Added validation for `updateHz == 0`.
- Removed redundant `Wire.begin()` call, handled by the Adafruit MPU6050 initialization routine.

---

## Author

**Babatunde Tsh**

- GitHub: [BabatundeTsh](https://github.com/BabatundeTsh)
- Repository: [RocketGuidance](https://github.com/BabatundeTsh/RocketGuidance)

---

## License

This project is licensed under the **MIT License**.

See the [LICENSE](LICENSE) file for details.

---

<div align="center">

**RocketGuidance — Version 1.0.2**

Developed by **Babatunde Tsh**

</div>

**Disclaimer:** This software is provided without warranty. It is not flight-certified and must not be treated as a complete or safety-certified flight-control system.
