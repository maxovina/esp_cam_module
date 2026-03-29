#include "http_task.h"

static const int maxRetries = 3;
static const int retryDelayMs = 2000;

static const char* serverName = "http://10.0.0.4:5000/doorbell";

static HTTPClient http;

void httpTask(void *pvParameters) {
    HttpTaskParams* params = (HttpTaskParams*)pvParameters;
    QueueHandle_t localQueue = params->dataQueue;

    uint8_t buffer;

    for(;;){
        if (xQueueReceive(localQueue, &buffer, portMAX_DELAY)){
            unsigned long startTime = millis();
            
            bool success = false;
            int attempts = 0;

            camera_fb_t *pic = esp_camera_fb_get(); 
            esp_camera_fb_return(pic); // Discard stale frame
            pic = esp_camera_fb_get(); // Capture fresh frame
            if (pic) {
                    while(!success && attempts < maxRetries){
                        attempts++;

                        http.begin(serverName);
                        http.addHeader("X-API-Key", "secret");
                        http.addHeader("Content-Type", "image/jpeg");
                        http.setReuse(false);

                        int httpResponseCode = http.POST(pic->buf, pic->len);
                        unsigned long duration = millis() - startTime;

                        if (httpResponseCode > 0) {
                            Serial.printf("HTTP Success: %d (Duration: %lu ms) (Attempt %d/%d)\n", 
                                httpResponseCode, 
                                duration,
                                attempts,
                                maxRetries    
                            );
                            success = true;
                        } else {
                            Serial.printf("HTTP Error: %s (Code: %d) (Attempt %d/%d) \n", 
                                http.errorToString(httpResponseCode).c_str(), 
                                httpResponseCode,
                                attempts,
                                maxRetries
                            );
                        }
                        http.end(); 
                    }
                    if (!success){
                        Serial.printf("E: Transmission failed after %d retries", maxRetries);
                    }
                    esp_camera_fb_return(pic);
            } else {
                Serial.println("E: Camera capture failed - buffer unavailable.");
            }
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}