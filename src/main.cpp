#include "Arduino.h"
// #include <WiFi.h>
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
#include "button_handler.h"
#include "http_task.h"
#include "http_server.h"
#include "wifi_connect.h"
#include "nvs_manager.h"
#include "system_control.h"

QueueHandle_t dataQueue;
static HttpTaskParams httpParams;
// AsyncWebServer  server(80);

String header;

const uint8_t BTN_PIN = 14;
const uint8_t SETUP_BTN_PIN = 13;

const char* ssid = "O2-Internet-439";
const char* password = "ErcFQChg";

// const char* APssid = "Hotspot-test";
// const char* APpassword = "myhotspot";

// IPAddress local_IP(10, 0, 0, 16);
// IPAddress gateway(10, 0, 0, 138);
// IPAddress subnet(255, 255, 255, 0);

bool triggerSetup = false;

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

void setup() {
    Serial.begin(115200);

    dataQueue = xQueueCreate(10, sizeof(uint8_t));
    httpParams.dataQueue = dataQueue;
    Sys::init_restart_manager();

    pinMode(BTN_PIN, INPUT_PULLUP);
    pinMode(SETUP_BTN_PIN, INPUT_PULLUP);

    //** CHECK IF USER WANTS TO ENTER SETUP MODE */
    
    uint8_t setupBtnLastState = LOW;
    unsigned long graceStart = millis();
    const unsigned long graceDuration  = 5000;

    Serial.println("Starting 5 second window to enter setup mode");
    while(millis() - graceStart < graceDuration){
        if(digitalRead(SETUP_BTN_PIN) == LOW){
            triggerSetup = true;
            Serial.println("Entering setup mode");
            break;
        }
    }
    Serial.println("Window to enter setup has expired");

    if (triggerSetup==true){
        buildWebServer();
    } else {
        Serial.println("Window to enter setup has expired");
        Serial.println("Starting in normal mode...");
        connectToAP();
        

        uint8_t currentChannel;
        wifi_second_chan_t secondChannel;
        esp_wifi_get_channel(&currentChannel, &secondChannel);
        Serial.printf("Actual Radio Channel: %d\n", currentChannel);
    
        if (esp_camera_init(&camera_config) != ESP_OK) {
            Serial.println("\nCamera Init Failed");
            return;
        }
        Serial.println("\nCamera Initialized");
    
        xTaskCreate(httpTask, "HTTP_Task", 4096, (void*)&httpParams, 1, NULL);
        Serial.println("Ready! Press the button...");
    }
}

void loop() {
    if(triggerSetup == false){
        handleButtonLogic(BTN_PIN, dataQueue, 5000);
    }
    delay(10); 
}