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
#include "config/board_pins.h"
#include "system_init.h"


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
    pinMode(BTN_PIN, INPUT);
    pinMode(SETUP_BTN_PIN, INPUT_PULLUP);
    pinMode(PIR_PIN, INPUT);
    pinMode(LED_PIN, OUTPUT);


    INIT::init_system();
}

void loop() {
}