#include <Arduino.h>

// Shared command state owned by web_server.cpp
// Phase 1: global variables — deliberately simple, intentionally impure
extern float target_v;
extern float target_w;

void MotorDriver_set(float left, float right);

void Control_update() {
    // Differential mixing: convert (v, w) intent into left/right effort
    float left  = target_v - target_w;
    float right = target_v + target_w;

    MotorDriver_set(left, right);
}
