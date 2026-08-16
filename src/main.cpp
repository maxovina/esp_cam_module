#include "Arduino.h"
#include "config/board_pins.h"
#include "core/system_init.h"



void setup() {
    Serial.begin(115200);
    pinMode(BTN_PIN, INPUT);
    pinMode(SETUP_BTN_PIN, INPUT_PULLUP);
    pinMode(PIR_PIN, INPUT);
    pinMode(LED_PIN, OUTPUT);


    INIT::init_system();
}

void loop() {
}