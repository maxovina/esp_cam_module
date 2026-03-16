#include "Arduino.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_log.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <sys/param.h>
#include <string.h>
#include <HTTPClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <esp_wifi.h>
#include "camera_config.h"

QueueHandle_t dataQueue;

const char* ssid = "O2-Internet-439";
const char* password = "ErcFQChg";

const char* serverName = "http://10.0.0.1:5000/doorbell";

IPAddress local_IP(10, 0, 0, 16);
IPAddress gateway(10, 0, 0, 138);
IPAddress subnet(255, 255, 255, 0);

typedef struct struct_message {
    uint8_t buttonPressed; 
} struct_message;

struct_message myData;

void readMacAddress(){
  uint8_t baseMac[6];
  esp_err_t ret = esp_wifi_get_mac(WIFI_IF_STA, baseMac);
  if (ret == ESP_OK) {
    Serial.printf("%02x:%02x:%02x:%02x:%02x:%02x\n",
                  baseMac[0], baseMac[1], baseMac[2],
                  baseMac[3], baseMac[4], baseMac[5]);
  } else {
    Serial.println("Failed to read MAC address");
  }
}



HTTPClient http;


void httpTask(void *pvParameters) {
    for(;;){
        if (xQueueReceive(dataQueue, &myData, portMAX_DELAY)){
            unsigned long startTime = millis();
            
            // Diagnostic: Capture memory state before camera acquisition
            size_t freeInternalStart = heap_caps_get_free_size(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
            size_t freePSRAMStart = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
            
            camera_fb_t *pic = esp_camera_fb_get();
            if (pic) {
                // Diagnostic: Monitor heap after acquisition
                size_t freeInternalMid = heap_caps_get_free_size(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
                size_t largestBlockInternal = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
                
                Serial.printf("\n--- Diagnostic Telemetry ---\n");
                Serial.printf("Image Length: %zu bytes\n", pic->len);
                Serial.printf("Internal SRAM Free: %zu (Min: %zu)\n", freeInternalMid, heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL));
                Serial.printf("Largest Contiguous Internal Block: %zu\n", largestBlockInternal);
                Serial.printf("PSRAM Free: %zu\n", heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
                Serial.printf("Stack High Water Mark: %u\n", uxTaskGetStackHighWaterMark(NULL));

                http.begin(serverName);
                http.addHeader("X-API-Key", "secret");
                http.addHeader("Content-Type", "image/jpeg");
                http.setReuse(false); // Force a clean handshake for every single image

                // Optimization: Pass pic->buf directly to avoid redundant allocation
                int httpResponseCode = http.POST(pic->buf, pic->len);
                unsigned long duration = millis() - startTime;

                if (httpResponseCode > 0) {
                    Serial.printf("HTTP Success: %d (Duration: %lu ms)\n", httpResponseCode, duration);
                } else {
                    // Diagnostic: Map error code to specific failure mode
                    Serial.printf("HTTP Error: %s (Code: %d)\n", http.errorToString(httpResponseCode).c_str(), httpResponseCode);
                    if (httpResponseCode == HTTPC_ERROR_CONNECTION_REFUSED || httpResponseCode == -1) {
                        Serial.println("Analysis: Possible TCP timeout or buffer exhaustion.");
                    }
                    Serial.printf("WiFi Status: %d\n", WiFi.status());
                    if (WiFi.status() != WL_CONNECTED) {
                        Serial.println("Diagnosis: WiFi disconnected during transmission.");
                    }
                }
                
                http.end();
                esp_camera_fb_return(pic);
            } else {
                Serial.println("E: Camera capture failed - buffer unavailable.");
            }

            // Post-upload cooldown
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}

// 4. Fast Callback
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
    if (len == sizeof(myData)) {
      memcpy(&myData, incomingData, len);
      if(myData.buttonPressed == 1) {
        xQueueSend(dataQueue, &myData, 0);
      }
    }
}



void setup() {
    Serial.begin(115200);
    dataQueue = xQueueCreate(10, sizeof(struct_message));
    http.setTimeout(10000); // Set to 10 seconds
    if (esp_camera_init(&camera_config) != ESP_OK) {
        Serial.println("\nCamera Init Failed");
        return;
    }
    Serial.println("\nCamera Initialized");
    WiFi.config(local_IP, gateway, subnet);
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);
    readMacAddress();
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    uint8_t currentChannel;
    wifi_second_chan_t secondChannel;
    esp_wifi_get_channel(&currentChannel, &secondChannel);
    Serial.printf("Actual Radio Channel: %d\n", currentChannel);
    // Serial.println("\nWiFi Connected");
    // Serial.printf("\nConnected to AP on Channel: %d\n", WiFi.channel());

    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("ESP-NOW Init Failed");
        return;
    }
    Serial.println("ESP-NOW Initialized");
    esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));

    xTaskCreate(httpTask, "HTTP_Task", 4096, NULL, 1, NULL);
    Serial.println("Ready! Press the button on the trigger ESP32...");
}

void loop() {
}
