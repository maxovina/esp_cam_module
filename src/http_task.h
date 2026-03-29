#ifndef HTTP_TASK_H
#define HTTP_TASK_H

#include <HTTPClient.h>
#include "esp_camera.h"

struct HttpTaskParams {
    QueueHandle_t dataQueue;
};

void httpTask(void *pvParameters);


#endif