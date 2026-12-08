#include "RocketGuidance.h"
/* ============================ VERSION BANNER ============================ */
#if defined(ARDUINO_ARCH_AVR)     || defined(ARDUINO_ARCH_ESP32)   || \
    defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_SAMD)    || \
    defined(ARDUINO_ARCH_STM32)   || defined(ARDUINO_ARCH_RP2040)
  #pragma message("======================================================")
  #pragma message("  RocketGuidance  v" VERSION_STRING "  by " AU)
  #pragma message("  Arduino library for RocketGuidance")
  #pragma message("======================================================")
#endif

RocketGuidance::RocketGuidance() {}

bool RocketGuidance::begin(const Config& config) {
  cfg_ = config;

  // FIX 3: reject invalid update rate
  if (cfg_.updateHz == 0) {
    Serial.println("ERROR: updateHz must be > 0");
    return false;
  }
  nominalDt_ = 1.0f / cfg_.updateHz;

  pitchServo_.attach(cfg_.pitchServoPin);
  yawServo_.attach(cfg_.yawServoPin);
  centerServos();

  // FIX 4: let Adafruit_MPU6050::begin() call Wire.begin() itself.
  //         If you need custom SDA/SCL, replace with Wire.begin(sda, scl)
  //         BEFORE calling mpu_.begin(), and do NOT call Wire.begin() again.
  if (!mpu_.begin(cfg_.imuI2CAddress)) {
    Serial.println("MPU6050 not found - check wiring / I2C address");
    return false;
  }

  mpu_.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu_.setFilterBandwidth(MPU6050_BAND_21_HZ);
  mpu_.setAccelerometerRange(MPU6050_RANGE_4_G);

  if (!calibrateGyro()) {
    Serial.println("Gyro calibration failed");
    return false;
  }

  lastUpdateUs_ = micros();
  armed_ = false;

  pitchIntegral_ = yawIntegral_ = 0.0f;
  prevPitchRate_ = prevYawRate_ = 0.0f;

  return true;
}

void RocketGuidance::arm() {
  // FIX 1: refresh rates + prevRate before enabling control so the
  //         first PID cycle sees zero derivative.
  readRates();
  prevPitchRate_ = pitchRate_;
  prevYawRate_ = yawRate_;
  pitchIntegral_ = yawIntegral_ = 0.0f;
  armed_ = true;
}

void RocketGuidance::disarm() {
  armed_ = false;
  centerServos();
  pitchIntegral_ = yawIntegral_ = 0.0f;
}

void RocketGuidance::update() {
  uint32_t now = micros();
  uint32_t dtUs = now - lastUpdateUs_;  // wrap-safe (unsigned)
  uint32_t periodUs = (uint32_t)(nominalDt_ * 1e6f);

  if (dtUs < periodUs) return;

  float dt = dtUs / 1000000.0f;

  // FIX 2: clamp dt to prevent derivative / integrator explosions on stalls
  float dtMax = nominalDt_ * cfg_.maxDtFactor;
  if (dt > dtMax) dt = dtMax;

  lastUpdateUs_ = now;

  readRates();

  if (!armed_) {
    // FIX 6: keep prevRate current while disarmed
    prevPitchRate_ = pitchRate_;
    prevYawRate_ = yawRate_;
    return;
  }

  float pitchCmd = computePID(pitchRate_, pitchIntegral_, prevPitchRate_, dt);
  float yawCmd = computePID(yawRate_, yawIntegral_, prevYawRate_, dt);

  applyServoOutputs(pitchCmd, yawCmd);
}

void RocketGuidance::setRates(float pitchRate, float yawRate) {
  pitchRate_ = pitchRate;
  yawRate_ = yawRate;
}

// -----------------------------------------------------------------------------
// IMU
// -----------------------------------------------------------------------------

bool RocketGuidance::calibrateGyro() {
  Serial.print("Calibrating gyro (");
  Serial.print(cfg_.calibrationSamples);
  Serial.println(" samples) - keep rocket stationary...");

  float sumPitch = 0.0f, sumYaw = 0.0f;

  for (uint16_t i = 0; i < cfg_.calibrationSamples; i++) {
    sensors_event_t a, g, temp;
    mpu_.getEvent(&a, &g, &temp);
    sumPitch += g.gyro.y * 180.0f / PI;  // rad/s -> deg/s
    sumYaw += g.gyro.z * 180.0f / PI;
    delay(2);
  }

  gyroOffsetPitch_ = sumPitch / cfg_.calibrationSamples;
  gyroOffsetYaw_ = sumYaw / cfg_.calibrationSamples;

  Serial.print("Gyro offsets (deg/s) - Pitch: ");
  Serial.print(gyroOffsetPitch_);
  Serial.print("  Yaw: ");
  Serial.println(gyroOffsetYaw_);

  // FIX 5: reject implausible offsets (moving rocket / broken IMU)
  if (fabsf(gyroOffsetPitch_) > cfg_.maxCalibrationOffset || fabsf(gyroOffsetYaw_) > cfg_.maxCalibrationOffset) {
    Serial.println("ERROR: calibration offset out of range - keep rocket still");
    return false;
  }
  return true;
}

void RocketGuidance::readRates() {
  sensors_event_t a, g, temp;
  mpu_.getEvent(&a, &g, &temp);
  pitchRate_ = (g.gyro.y * 180.0f / PI) - gyroOffsetPitch_;
  yawRate_ = (g.gyro.z * 180.0f / PI) - gyroOffsetYaw_;
}

// -----------------------------------------------------------------------------
// PID / servo helpers
// -----------------------------------------------------------------------------

float RocketGuidance::computePID(float rate, float& integral,
                                 float& prevRate, float dt) {
  float error = 0.0f - rate;  // stabilization: target = 0

  float pTerm = cfg_.kp * error;

  integral += error * dt;
  integral = constrain(integral, -cfg_.integralLimit, cfg_.integralLimit);
  float iTerm = cfg_.ki * integral;

  float dRate = (rate - prevRate) / dt;
  float dTerm = -cfg_.kd * dRate;  // d(error)/dt = -d(rate)/dt
  prevRate = rate;

  float output = pTerm + iTerm + dTerm;
  return constrain(output, -(float)cfg_.servoRange, (float)cfg_.servoRange);
}

void RocketGuidance::applyServoOutputs(float pitchCmd, float yawCmd) {
  int pitchPos = cfg_.servoCenter + (int)pitchCmd;
  int yawPos = cfg_.servoCenter + (int)yawCmd;

  pitchPos = constrain(pitchPos,
                       cfg_.servoCenter - cfg_.servoRange,
                       cfg_.servoCenter + cfg_.servoRange);
  yawPos = constrain(yawPos,
                     cfg_.servoCenter - cfg_.servoRange,
                     cfg_.servoCenter + cfg_.servoRange);

  pitchServo_.write(pitchPos);
  yawServo_.write(yawPos);
}

void RocketGuidance::centerServos() {
  pitchServo_.write(cfg_.servoCenter);
  yawServo_.write(cfg_.servoCenter);
}
