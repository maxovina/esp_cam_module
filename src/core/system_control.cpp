#include "system_control.h"
#include "deep_sleep_manager.h"
#include "config/board_pins.h"
#include "system_init.h"

#include <WiFi.h>

static AsyncWebServer* web_server = nullptr;
static TaskHandle_t restart_task_handle = NULL;



namespace Sys{
    static void restart_execution_task(void* pvParameters) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        perform_system_teardown();
        Serial.println("500ms to restart");
        vTaskDelay(pdMS_TO_TICKS(500));
        esp_restart();
    }

    void perform_system_teardown(){
        if (web_server != nullptr) {
            web_server->end();
        }
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
        // Flush serial buffer to ensure logs are written before power state changes
        Serial.flush();
        
    }

    void register_webserver(AsyncWebServer* server_ptr){
        web_server = server_ptr;
    }



    bool evaluate_setup_mode(){
        uint8_t setupBtnLastState = LOW;
        unsigned long graceStart = millis();
        const unsigned long graceDuration  = 5000;

        Serial.println("Starting 5 second window to enter setup mode");
        while(millis() - graceStart < graceDuration){
            if (digitalRead(SETUP_BTN_PIN) == LOW) return true;
        }
        Serial.println("Window to enter setup has expired");
        Serial.println("Starting in normal mode...");
        return false;
    }

    void init_restart_manager() {
        xTaskCreate(
            restart_execution_task,
            "restart_task",
            4096,
            NULL,
            configMAX_PRIORITIES - 1,
            &restart_task_handle
        );
    }

    void request_restart(){
        if (restart_task_handle != NULL) xTaskNotifyGive(restart_task_handle);
        Serial.println("Requesting restart...");
    }
}

