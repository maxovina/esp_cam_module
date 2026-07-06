#include "wifi_connect.h"

#include "core/nvs_manager.h"

#include <WiFi.h>
#include <esp_wifi.h>

static IPAddress local_IP(10, 0, 0, 16);
static IPAddress gateway(10, 0, 0, 138);
static IPAddress subnet(255, 255, 255, 0);

static const char* ssid = "O2-Internet-439";
static const char* password = "ErcFQChg";

static void printOutMeta(NvsManager::WifiMeta* meta){
    char bssidStr[18];
    snprintf(bssidStr, sizeof(bssidStr), "%02X:%02X:%02X:%02X:%02X:%02X",
                 meta->bssid[0], meta->bssid[1], meta->bssid[2],
                 meta->bssid[3], meta->bssid[4], meta->bssid[5]);
    Serial.printf("Channel: %d | BSSID: %s\n", meta->channel, bssidStr);
}

static void saveNewMeta(){
    NvsManager::WifiMeta newMeta;
    memcpy(newMeta.bssid, WiFi.BSSID(), sizeof(newMeta.bssid));
    newMeta.channel = WiFi.channel();

    if(NvsManager::writeWifiMeta(&newMeta)){
        Serial.println("New WiFi metadata saved!");
    } else{
        Serial.println("ERROR: New metadata failed to save...");
    }
}

void connectToAP(){
    WiFi.config(local_IP, gateway, subnet);
    WiFi.mode(WIFI_AP_STA);
    WiFi.setSleep(false);

    NvsManager::WifiMeta newMeta;
    bool metaValid = NvsManager::getWifiMeta(&newMeta);

    if(metaValid && newMeta.channel != 0){
        printOutMeta(&newMeta);
        Serial.printf("Attempting BSSID pinning\n");
        WiFi.begin(ssid, password, newMeta.channel, newMeta.bssid);
    } else {
        Serial.println("ERROR: Retrieving metadata failed...");
        Serial.println("Attempting standard AP connecting");
        WiFi.begin(ssid, password);
    }

    unsigned long startAttempt = millis();
    while(WiFi.status() != WL_CONNECTED && millis() - startAttempt < 3500) { 
            delay(100); 
            Serial.print(".");
        }

    
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.disconnect();
        WiFi.begin(ssid, password); 
        while (WiFi.status() != WL_CONNECTED) { 
            delay(500); 
            Serial.print(".");
        }

    }
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("Connection successful. Synchronizing NVS metadata.");
        saveNewMeta();
    } else {
        Serial.println("Connection failed. Aborting NVS write to prevent data corruption.");
    }

    uint8_t currentChannel;
    wifi_second_chan_t secondChannel;
    esp_wifi_get_channel(&currentChannel, &secondChannel);
    Serial.printf("Actual Radio Channel: %d\n", currentChannel);
}