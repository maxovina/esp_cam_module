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
#include <Preferences.h>
#include "camera_config.h"

QueueHandle_t dataQueue;
Preferences preferences;

const uint8_t BTN_PIN = 12;
uint8_t lastState = LOW;
int currentState; 

unsigned long lastSendTime = 0;
const unsigned long sendInterval = 5000; 

uint8_t dummy = 1;

const char* ssid = "O2-Internet-439";
const char* password = "ErcFQChg";

const char* serverName = "http://10.0.0.4:5000/doorbell";

IPAddress local_IP(10, 0, 0, 16);
IPAddress gateway(10, 0, 0, 138);
IPAddress subnet(255, 255, 255, 0);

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
    const int maxRetries = 3;
    const int retryDelayMs = 2000;

    uint8_t buffer;

    for(;;){
        if (xQueueReceive(dataQueue, &buffer, portMAX_DELAY)){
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



void setup() {
    Serial.begin(115200);


    dataQueue = xQueueCreate(10, sizeof(uint8_t));

    pinMode(BTN_PIN, INPUT_PULLUP);

    preferences.begin("wifi-meta", false);

    WiFi.config(local_IP, gateway, subnet);
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);

    int lastChannel = preferences.getInt("channel", 0);
    uint8_t lastBSSID[6];
    preferences.getBytes("bssid", lastBSSID, 6);
    char bssidStr[18];
    snprintf(bssidStr, sizeof(bssidStr), "%02X:%02X:%02X:%02X:%02X:%02X",
         lastBSSID[0], lastBSSID[1], lastBSSID[2],
         lastBSSID[3], lastBSSID[4], lastBSSID[5]);
    Serial.printf("Saved channel: %d | Saved BSSID: %s\n", lastChannel, bssidStr);

    if (lastChannel != 0 && lastBSSID != 0){
        Serial.printf("Attempting BSSID pinning\n");
        WiFi.begin(ssid, password, lastChannel, lastBSSID);
    } else {
        Serial.printf("Attempting standard AP connecting\n");
        WiFi.begin(ssid, password);
    }

    unsigned long startAttempt = millis();
    while(WiFi.status() != WL_CONNECTED && millis() - startAttempt < 2000) { 
            delay(100); 
            Serial.print(".");
        }

    
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.begin(ssid, password); 
        while (WiFi.status() != WL_CONNECTED) { 
            delay(500); 
            Serial.print(".");
        }

    }

    preferences.putInt("channel", WiFi.channel());
    preferences.putBytes("bssid", WiFi.BSSID(), 6);
    preferences.end();

    uint8_t currentChannel;
    wifi_second_chan_t secondChannel;
    esp_wifi_get_channel(&currentChannel, &secondChannel);
    Serial.printf("Actual Radio Channel: %d\n", currentChannel);

    if (esp_camera_init(&camera_config) != ESP_OK) {
        Serial.println("\nCamera Init Failed");
        return;
    }
    Serial.println("\nCamera Initialized");

    xTaskCreate(httpTask, "HTTP_Task", 4096, NULL, 1, NULL);
    Serial.println("Ready! Press the button...");
}

void loop() {
  currentState = digitalRead(BTN_PIN);
  unsigned long currentTime = millis();

  if (lastState == LOW && currentState == HIGH) {
    Serial.println("Button Pressed!");
    if (currentTime - lastSendTime >= sendInterval) {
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
  delay(10); 
}