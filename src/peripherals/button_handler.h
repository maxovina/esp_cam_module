#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include <Arduino.h>

struct buttonTaskParams {
    QueueHandle_t dataQueue;
    int button_pin;
    unsigned long cooldown;
};

void buttonTask(void *pvParameters);


#endif