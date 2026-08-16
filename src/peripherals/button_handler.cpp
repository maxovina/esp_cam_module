#include "button_handler.h"

static unsigned long lastSendTime = 0;
static uint8_t dummy = 1;
static uint8_t lastState = LOW; 


void handleButtonLogic(buttonTaskParams* params){
    int currentState = digitalRead(params->button_pin);
    unsigned long currentTime = millis();
    
    if (lastState == LOW && currentState == HIGH) {
        if (currentTime - lastSendTime >= params->cooldown) {
            Serial.println("Button Pressed!");
            if(params->on_press != nullptr){
                params->on_press();
            }
            if(params->dataQueue != NULL){
                xQueueSend(params->dataQueue, &dummy, 0);
            }
            lastSendTime = currentTime; 
        } else {
            float timeLeft = (params->cooldown - (currentTime - lastSendTime)) / 1000.0;
            Serial.print("Cooldown active. Please wait ");
            Serial.print(timeLeft);
            Serial.println("s.");
        }
    }
    lastState = currentState;
}
void buttonTask(void *pvParameters){
    buttonTaskParams* params = (buttonTaskParams*)pvParameters;

    for(;;){
        handleButtonLogic(params);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
