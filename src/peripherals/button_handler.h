#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include <Arduino.h>

typedef void (*ActionCallback)();

struct buttonTaskParams {
    QueueHandle_t dataQueue = NULL;
    int button_pin;
    unsigned long cooldown = 0;
    ActionCallback on_press;
};

void buttonTask(void *pvParameters);


#endif