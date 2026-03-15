#include <Arduino.h>

void WebServer_init();
void WebServer_tick();
void MotorDriver_init();
void Control_update();

void setup() {
    Serial.begin(115200);
    WebServer_init();
    MotorDriver_init();
}

void loop() {
    WebServer_tick();
    Control_update();
}
