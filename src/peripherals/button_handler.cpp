#include "button_handler.h"
#include "core/deep_sleep_manager.h"



static unsigned long lastSendTime = 0;
static uint8_t dummy = 1;
static uint8_t lastState = LOW; 

void buttonTask(void *pvParameters){
    buttonTaskParams* params = (buttonTaskParams*)pvParameters;

    for(;;){
        handleButtonLogic(params->button_pin, params->dataQueue, params->cooldown);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void handleButtonLogic(uint8_t BTN_PIN, QueueHandle_t dataQueue, unsigned long sendInterval){
    int currentState = digitalRead(BTN_PIN);
    unsigned long currentTime = millis();

    if (lastState == LOW && currentState == HIGH) {
        if (currentTime - lastSendTime >= sendInterval) {
            Serial.println("Button Pressed!");
            DS::reset_ds_timer(); 
            xQueueSend(dataQueue, &dummy, 0);
            lastSendTime = currentTime; 
        } else {
            float timeLeft = (sendInterval - (currentTime - lastSendTime)) / 1000.0;
            Serial.print("Cooldown active. Please wait ");
            Serial.print(timeLeft);
            Serial.println("s.");
        }
    }
    lastState = currentState;
}
