#include <Arduino.h>

// ── Pin assignments ──────────────────────────────────────────────────────────
// Adjust these to match your wiring.

#define LEFT_DIR_A        25
#define LEFT_DIR_B        26
#define LEFT_SPEED_PWM    32

#define RIGHT_DIR_A       27
#define RIGHT_DIR_B       14
#define RIGHT_SPEED_PWM   33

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
    pinMode(LEFT_DIR_A,  OUTPUT);
    pinMode(LEFT_DIR_B,  OUTPUT);
    pinMode(RIGHT_DIR_A, OUTPUT);
    pinMode(RIGHT_DIR_B, OUTPUT);

    ledcSetup(CH_LEFT,  PWM_FREQ_HZ, PWM_BITS);
    ledcSetup(CH_RIGHT, PWM_FREQ_HZ, PWM_BITS);
    ledcAttachPin(LEFT_SPEED_PWM,  CH_LEFT);
    ledcAttachPin(RIGHT_SPEED_PWM, CH_RIGHT);

    // Start stopped
    setMotor(LEFT_DIR_A,  LEFT_DIR_B,  CH_LEFT,  0.0f);
    setMotor(RIGHT_DIR_A, RIGHT_DIR_B, CH_RIGHT, 0.0f);

    Serial.println("[MotorDriver] ready");
}

void MotorDriver_set(float left, float right) {
    setMotor(LEFT_DIR_A,  LEFT_DIR_B,  CH_LEFT,  left);
    setMotor(RIGHT_DIR_A, RIGHT_DIR_B, CH_RIGHT, right);
}
