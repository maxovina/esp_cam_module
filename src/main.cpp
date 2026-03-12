#include "Arduino.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_log.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <sys/param.h>
#include <string.h>
#include <HTTPClient.h>
#include <esp_wifi.h>
#include "camera_config.h"


const char* ssid = "O2-Internet-439";
const char* password = "ErcFQChg";

const char* serverName = "http://10.0.0.1:5000/doorbell";

// 1. Signaling Flag
volatile bool take_photo = false;

// 2. Data Structure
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

// 4. Fast Callback
void OnDataRecv(const uint8_t * mac, const uint8_t *incomingData, int len) {
    if (len == sizeof(myData)) {
      memcpy(&myData, incomingData, len);
      if(myData.buttonPressed == 1) {
        take_photo = true;
      }
    }
}

HTTPClient http;

void setup() {
    Serial.begin(115200);
    nvs_flash_init();
    // Initialize Camera
    if (esp_camera_init(&camera_config) != ESP_OK) {
        Serial.println("\nCamera Init Failed");
        return;
    }
    Serial.println("\nCamera Initialized");
    
    WiFi.mode(WIFI_STA);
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

    Serial.println("Ready! Press the button on the trigger ESP32...");
}

void loop() {
    if (take_photo) {
        Serial.println("Triggered! Capturing...");
        
        // Brief pause to allow camera sensor to stabilize
        delay(200); 

        camera_fb_t *pic = esp_camera_fb_get();
        if (pic) {
            
            http.begin(serverName);
            http.addHeader("X-API-Key", "secret");
            
            // The blocking call handles the transmission timing
            int httpResponseCode = http.POST(pic->buf, pic->len);
            
            if (httpResponseCode > 0) {
                Serial.printf("HTTP POST Success: %d\n", httpResponseCode);
            } else {
                Serial.printf("HTTP POST Error: %s\n", http.errorToString(httpResponseCode).c_str());
            }
            http.end();
            
            
            
            
            // Small post-upload delay for socket cleanup
            delay(1000); 
        } else {
            Serial.println("Capture Failed");
        }
        esp_camera_fb_return(pic);
        take_photo = false; 
    }
    delay(50);
}
