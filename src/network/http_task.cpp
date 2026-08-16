#include "http_task.h"
#include "core/deep_sleep_manager.h"
#include "core/nvs_manager.h"

static const int maxRetries = 3;
static const int retryDelayMs = 2000;

static const char* serverName = "http://10.0.0.1:5000/doorbell";

static HTTPClient http;

void httpTask(void *pvParameters) {

    httpTaskParams* params = (httpTaskParams*)pvParameters;
    QueueHandle_t localQueue = params->dataQueue;
    NvsManager::DevInfo devInfo;
    bool devInfoValid = NvsManager::getDevInfo(&devInfo);

    uint8_t buffer;

    for(;;){
        if (xQueueReceive(localQueue, &buffer, portMAX_DELAY)){
            uint32_t startTime = millis();
            
            char eventId[32];
            snprintf(eventId, sizeof(eventId), "%u-%u", devInfo.boot_count, startTime);

            bool success = false;
            int attempts = 0;

            camera_fb_t *pic = esp_camera_fb_get(); 
            esp_camera_fb_return(pic);
            pic = esp_camera_fb_get();
            if (pic) {
                    while(!success && attempts < maxRetries){
                        attempts++;

                        http.begin(serverName);
                        http.addHeader("X-API-Key", "secret");
                        http.addHeader("Serial-Number", devInfo.serial_no);
                        http.addHeader("Event-ID", eventId);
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
            DS::reset_ds_timer(); //reset deepsleep timer
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}