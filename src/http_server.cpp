#include "http_server.h"

#include "ESPAsyncWebServer.h"
#include "AsyncTCP.h"
#include "LittleFS.h"
#include "ArduinoJson.h"
#include "nvs_manager.h"
#include "system_control.h"

AsyncWebServer  server(80);

static const char* ssid = "Hotspot-test";
static const char* password = "myhotspot";

String jsonNetworks;

bool scanNetworks(String* jsonNetworks){
    int n = WiFi.scanNetworks();
    if(n > 20) n = 20; // Cap at 20
    
    JsonDocument doc;
    JsonArray root = doc.to<JsonArray>();

    String output;

    Serial.printf("Numbers of networks: %u \n", n);
    if(n > 0){
        for(int i = 0; i < n; i++){
            JsonArray network = root.add<JsonArray>();
            network.add(WiFi.SSID(i));
            network.add(WiFi.RSSI(i));
            Serial.printf("%u) SSID: %s, size: %u bytes | RSSI: %d dBm, size: %u bytes\n", 
                i,
                WiFi.SSID(i).c_str(), 
                sizeof(WiFi.SSID(i)), 
                WiFi.RSSI(i),
                sizeof(WiFi.RSSI(i)));
        }
    }
    serializeJson(doc, output);
    Serial.println(output);

    if (jsonNetworks != nullptr){
        *jsonNetworks = output;
        return true;
    } else {
        return false;
    }
        
}

static void handleSetupBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, data, len);

    if (error) {
        request->send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    const char* newSSID = doc[0];
    const char* newPassword = doc[1];
    int restartFlag = doc[2];

    if(newSSID[0] != '\0' && newPassword[0] != '\0'){
        NvsManager::WifiCredentials newCreds;
        strlcpy(newCreds.ssid, newSSID, sizeof(newCreds.ssid));
        strlcpy(newCreds.password, newPassword, sizeof(newCreds.password));


        if (NvsManager::writeWifiCredentials(&newCreds)){
            Serial.println("New Wifi credentials saved!");
        }
    }
    if(restartFlag == 1){
        Serial.println("Restarting...");
        Sys::request_restart();
    }

    Serial.printf("SSID: %s | Pass: %s | Restart: %d\n", newSSID, newPassword, restartFlag);
    
    // Process data here
}

// 2. Define the Request Handler
static void handleSetupRequest(AsyncWebServerRequest *request) {
    request->send(200, "text/plain", "Credentials Received");
}

void buildWebServer(){
    // Initialize LittleFS 
    if(!LittleFS.begin()){
        Serial.println("An Error has occurred while mounting LittleFS");
        return;
    }

    WiFi.softAP(ssid, password);
    Serial.print("AP IP address: ");
    Serial.println(WiFi.softAPIP());

    Serial.println("*****NETWORK SCAN********");
    if (scanNetworks(&jsonNetworks)){
        Serial.println("Scan successful!");
    } else {
        Serial.println("ERROR: Network scan failed");
    }
    Serial.println("***********************");

    // Route for root / web page
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/index.html", String(), false);
    });
    
    // Route to load style.css file
    server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/style.css", "text/css");
    });

    server.on("/get-networks", HTTP_GET, [](AsyncWebServerRequest *request){
        if (jsonNetworks.length() == 0) {
            request->send(200, "application/json", "[]");
        } else {
            request->send(200, "application/json", jsonNetworks);
        }
    });

    // server.on("/get-stored-network", HTTP_GET, [](AsyncWebServerRequest * request){

    // })

    server.on("/script.js", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(LittleFS, "/script.js", "application/javascript");
    });

    server.on("/setup", HTTP_POST, handleSetupRequest, NULL, handleSetupBody);

    server.begin();
    Sys::register_webserver(&server);
}