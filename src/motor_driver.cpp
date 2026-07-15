#include <Arduino.h>

// ── Pin assignments ──────────────────────────────────────────────────────────
// IBT-2 / BTS7960 dual-PWM wiring used in Phase 1.
// Forward  = RPWM active, LPWM off
// Reverse  = LPWM active, RPWM off

#define LEFT_RPWM   32
#define LEFT_LPWM   33

#define RIGHT_RPWM  25
#define RIGHT_LPWM  26

// ── LEDC (PWM) configuration ─────────────────────────────────────────────────

#define PWM_FREQ_HZ   1000
#define PWM_BITS      8           // 0–255
#define CH_LEFT_RPWM  0
#define CH_LEFT_LPWM  1
#define CH_RIGHT_RPWM 2
#define CH_RIGHT_LPWM 3

// ── Internal helpers ─────────────────────────────────────────────────────────

static void setMotor(int rpwmChannel, int lpwmChannel, float cmd) {
    int duty = (int)(fabsf(cmd) * 255.0f);
    duty = constrain(duty, 0, 255);

    if (cmd > 0.0f) {
        // Forward: RPWM active, LPWM off
        ledcWrite(rpwmChannel, duty);
        ledcWrite(lpwmChannel, 0);
    } else if (cmd < 0.0f) {
        // Reverse: LPWM active, RPWM off
        ledcWrite(rpwmChannel, 0);
        ledcWrite(lpwmChannel, duty);
    } else {
        // Stop: both PWM channels off
        ledcWrite(rpwmChannel, 0);
        ledcWrite(lpwmChannel, 0);
    }
}

// ── Public API ───────────────────────────────────────────────────────────────

void MotorDriver_init() {
    ledcSetup(CH_LEFT_RPWM,  PWM_FREQ_HZ, PWM_BITS);
    ledcSetup(CH_LEFT_LPWM,  PWM_FREQ_HZ, PWM_BITS);
    ledcSetup(CH_RIGHT_RPWM, PWM_FREQ_HZ, PWM_BITS);
    ledcSetup(CH_RIGHT_LPWM, PWM_FREQ_HZ, PWM_BITS);

    ledcAttachPin(LEFT_RPWM,   CH_LEFT_RPWM);
    ledcAttachPin(LEFT_LPWM,   CH_LEFT_LPWM);
    ledcAttachPin(RIGHT_RPWM,  CH_RIGHT_RPWM);
    ledcAttachPin(RIGHT_LPWM,  CH_RIGHT_LPWM);

    // Start stopped
    setMotor(CH_LEFT_RPWM, CH_LEFT_LPWM, 0.0f);
    setMotor(CH_RIGHT_RPWM, CH_RIGHT_LPWM, 0.0f);

    Serial.println("[MotorDriver] BTS7960 ready");
}

void MotorDriver_set(float left, float right) {
    setMotor(CH_LEFT_RPWM, CH_LEFT_LPWM, left);
    setMotor(CH_RIGHT_RPWM, CH_RIGHT_LPWM, right);
}
