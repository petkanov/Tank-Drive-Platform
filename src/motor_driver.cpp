#include <Arduino.h>

// ── Pin assignments ──────────────────────────────────────────────────────────
// Adjust these to match your wiring.

#define LEFT_IN1   25
#define LEFT_IN2   26
#define LEFT_PWM   32

#define RIGHT_IN1  27
#define RIGHT_IN2  14
#define RIGHT_PWM  33

// ── LEDC (PWM) configuration ─────────────────────────────────────────────────

#define PWM_FREQ_HZ  1000
#define PWM_BITS     8           // 0–255
#define CH_LEFT      0
#define CH_RIGHT     1

// ── Internal helpers ─────────────────────────────────────────────────────────

static void setMotor(int in1, int in2, int channel, float cmd) {
    int duty = (int)(fabsf(cmd) * 255.0f);
    duty = constrain(duty, 0, 255);

    if (cmd > 0.0f) {
        digitalWrite(in1, HIGH);
        digitalWrite(in2, LOW);
    } else if (cmd < 0.0f) {
        digitalWrite(in1, LOW);
        digitalWrite(in2, HIGH);
    } else {
        digitalWrite(in1, LOW);
        digitalWrite(in2, LOW);
    }

    ledcWrite(channel, duty);
}

// ── Public API ───────────────────────────────────────────────────────────────

void MotorDriver_init() {
    pinMode(LEFT_IN1,  OUTPUT);
    pinMode(LEFT_IN2,  OUTPUT);
    pinMode(RIGHT_IN1, OUTPUT);
    pinMode(RIGHT_IN2, OUTPUT);

    ledcSetup(CH_LEFT,  PWM_FREQ_HZ, PWM_BITS);
    ledcSetup(CH_RIGHT, PWM_FREQ_HZ, PWM_BITS);
    ledcAttachPin(LEFT_PWM,  CH_LEFT);
    ledcAttachPin(RIGHT_PWM, CH_RIGHT);

    // Start stopped
    setMotor(LEFT_IN1,  LEFT_IN2,  CH_LEFT,  0.0f);
    setMotor(RIGHT_IN1, RIGHT_IN2, CH_RIGHT, 0.0f);

    Serial.println("[MotorDriver] ready");
}

void MotorDriver_set(float left, float right) {
    setMotor(LEFT_IN1,  LEFT_IN2,  CH_LEFT,  left);
    setMotor(RIGHT_IN1, RIGHT_IN2, CH_RIGHT, right);
}
