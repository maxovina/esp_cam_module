#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include <Arduino.h>

void handleButtonLogic(uint8_t BTN_PIN, QueueHandle_t dataQueue, unsigned long sendInterval);

#endif