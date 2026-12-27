#include <RocketGuidance.h>

RocketGuidance guidance;

void setup() {
    Serial.begin(115200);
    delay(1000);   // allow serial monitor to open

    RocketGuidance::Config cfg;
    cfg.kp = 1.2f;
    cfg.ki = 0.01f;
    cfg.kd = 0.4f;
    cfg.pitchServoPin = 18;
    cfg.yawServoPin   = 19;
    cfg.servoCenter   = 90;
    cfg.servoRange    = 30;    // ±30°
    cfg.updateHz      = 100;   // 100 Hz control loop
    cfg.calibrationSamples = 500;   // ~1 second of stationary data

    if (!guidance.begin(cfg)) {
        Serial.println("Guidance init failed – halting");
        while (1);
    }

    Serial.println("Guidance ready. Send 'a' to arm, 'd' to disarm.");
}

void loop() {
    guidance.update();

    if (Serial.available()) {
        char c = Serial.read();
        if (c == 'a') {
            guidance.arm();
            Serial.println("Armed");
        } else if (c == 'd') {
            guidance.disarm();
            Serial.println("Disarmed");
        }
    }
}
