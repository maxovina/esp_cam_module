#include "button_handler.h"

static unsigned long lastSendTime = 0;
static uint8_t dummy = 1;
static uint8_t lastState = HIGH;

void handleButtonLogic(uint8_t BTN_PIN, QueueHandle_t dataQueue, unsigned long sendInterval){
    int currentState = digitalRead(BTN_PIN);
    unsigned long currentTime = millis();

    if (lastState == HIGH && currentState == LOW) {
        if (currentTime - lastSendTime >= sendInterval) {
            Serial.println("Button Pressed!");
            xQueueSend(dataQueue, &dummy, 0);
            lastSendTime = currentTime; 
        } else {
            // Calculate and display the remaining time
            float timeLeft = (sendInterval - (currentTime - lastSendTime)) / 1000.0;
            Serial.print("Cooldown active. Please wait ");
            Serial.print(timeLeft);
            Serial.println("s.");
        }
    }
    lastState = currentState;
}