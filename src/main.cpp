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
#include "ESPAsyncWebServer.h"
#include "AsyncTCP.h"
#include "LittleFS.h"
#include "camera_config.h"
#include "button_handler.h"
#include "http_task.h"


QueueHandle_t dataQueue;
static HttpTaskParams httpParams;
AsyncWebServer  server(80);

String header;

Preferences preferences;

const uint8_t BTN_PIN = 14;
const uint8_t SETUP_BTN_PIN = 13;

const char* ssid = "O2-Internet-439";
const char* password = "ErcFQChg";

const char* APssid = "Hotspot-test";
const char* APpassword = "myhotspot";

IPAddress local_IP(10, 0, 0, 16);
IPAddress gateway(10, 0, 0, 138);
IPAddress subnet(255, 255, 255, 0);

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

    pinMode(BTN_PIN, INPUT_PULLUP);
    pinMode(SETUP_BTN_PIN, INPUT_PULLUP);

    preferences.begin("wifi-meta", false);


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

    if(triggerSetup==true){
          // Initialize LittleFS
        if(!LittleFS.begin()){
            Serial.println("An Error has occurred while mounting LittleFS");
            return;
        }
        WiFi.softAP(APssid, APpassword);
        Serial.print("AP IP address: ");
        Serial.println(WiFi.softAPIP());

        // Route for root / web page
        server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
            request->send(LittleFS, "/index.html", String(), false);
        });
        
        // Route to load style.css file
        server.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request){
            request->send(LittleFS, "/style.css", "text/css");
        });

        server.begin();
    } else {

        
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
        
            xTaskCreate(httpTask, "HTTP_Task", 4096, (void*)&httpParams, 1, NULL);
            Serial.println("Ready! Press the button...");
    }


}

void loop() {
    if(triggerSetup == false){
        // WiFiClient client = server.available();   // Listen for incoming clients

        // if (client) {                             // If a new client connects,
        //     Serial.println("New Client.");          // print a message out in the serial port
        //     String currentLine = "";                // make a String to hold incoming data from the client
        //     while (client.connected()) {            // loop while the client's connected
        //         if (client.available()) {             // if there's bytes to read from the client,
        //             char c = client.read();             // read a byte, then
        //             Serial.write(c);                    // print it out the serial monitor
        //             header += c;
        //             if (c == '\n') {                    // if the byte is a newline character
        //                 // if the current line is blank, you got two newline characters in a row.
        //                 // that's the end of the client HTTP request, so send a response:
        //                 if (currentLine.length() == 0) {
        //                     // HTTP headers always start with a response code (e.g. HTTP/1.1 200 OK)
        //                     // and a content-type so the client knows what's coming, then a blank line:
        //                     client.println("HTTP/1.1 200 OK");
        //                     client.println("Content-type:text/html");
        //                     client.println("Connection: close");
        //                     client.println();
                            
        //                     // Display the HTML web page
        //                     client.println("<!DOCTYPE html><html>");
        //                     client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
        //                     client.println("<link rel=\"icon\" href=\"data:,\">");
        //                     // CSS to style the on/off buttons 
        //                     // Feel free to change the background-color and font-size attributes to fit your preferences
        //                     client.println("<style>html { font-family: Helvetica; display: inline-block; margin: 0px auto; text-align: center;}");
        //                     client.println(".button { background-color: #4CAF50; border: none; color: white; padding: 16px 40px;");
        //                     client.println("text-decoration: none; font-size: 30px; margin: 2px; cursor: pointer;}");
        //                     client.println(".button2 {background-color: #555555;}</style></head>");
                            
        //                     // Web Page Heading
        //                     client.println("<body><h1>ESP32 Web Server</h1>");
                    
        //                     client.println("</body></html>");
                            
        //                     // The HTTP response ends with another blank line
        //                     client.println();
        //                     // Break out of the while loop
        //                     break;
        //                 } else { // if you got a newline, then clear currentLine
        //                     currentLine = "";
        //                 }
        //             } else if (c != '\r') {  // if you got anything else but a carriage return character,
        //             currentLine += c;      // add it to the end of the currentLine
        //             }
        //         }
        //     }
        //     // Clear the header variable
        //     header = "";
        //     // Close the connection
        //     client.stop();
        //     Serial.println("Client disconnected.");
        //     Serial.println("");
        
        handleButtonLogic(BTN_PIN, dataQueue, 5000);
    }
    delay(10); 
}