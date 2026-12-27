
#ifndef ROCKET_GUIDANCE_H
#define ROCKET_GUIDANCE_H

#include <Arduino.h>
#include <Servo.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
/* ============================ LIBRARY INFO ============================ */
#define VERSION_MAJOR   1
#define VERSION_MINOR   0
#define VERSION_PATCH   0
#define VERSION_STRING  "1.0.0"
#define AU          "Babatunde Tunasha"
#define AU_EXPECTED_CRC   0x21A5
#define AU_EXPECTED_LEN   17


class RocketGuidance {
public:
    struct Config {
        float kp = 1.2f;
        float ki = 0.01f;
        float kd = 0.4f;

        uint8_t pitchServoPin = 18;
        uint8_t yawServoPin   = 19;
        int     servoCenter   = 90;
        int     servoRange    = 30;

        float    integralLimit = 20.0f;
        uint16_t updateHz      = 100;

        uint8_t  imuI2CAddress      = 0x68;
        uint16_t calibrationSamples = 500;

        // NEW: reject calibration if gyro zero-rate offset exceeds this (deg/s)
        float maxCalibrationOffset = 20.0f;
        // NEW: reject a loop-cycle dt larger than this many times the nominal period
        float maxDtFactor = 3.0f;
    };

    RocketGuidance();
    bool begin(const Config& config);
    void update();
    void arm();
    void disarm();
    bool isArmed() const { return armed_; }
    void setRates(float pitchRate, float yawRate);

private:
    Config cfg_;
    Servo  pitchServo_;
    Servo  yawServo_;
    Adafruit_MPU6050 mpu_;

    bool     armed_        = false;
    uint32_t lastUpdateUs_ = 0;
    float    nominalDt_    = 0.01f;   // NEW: cached 1/updateHz

    float pitchIntegral_ = 0.0f;
    float yawIntegral_   = 0.0f;
    float prevPitchRate_ = 0.0f;
    float prevYawRate_   = 0.0f;

    float pitchRate_ = 0.0f;
    float yawRate_   = 0.0f;

    float gyroOffsetPitch_ = 0.0f;
    float gyroOffsetYaw_   = 0.0f;

    bool  calibrateGyro();
    void  readRates();
    float computePID(float rate, float& integral, float& prevRate, float dt);
    void  applyServoOutputs(float pitchCmd, float yawCmd);
    void  centerServos();
};

#endif
