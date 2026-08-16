#include "system_init.h"

#include "system_control.h"
#include "network/http_server.h"
#include "network/http_task.h"
#include "network/wifi_connect.h"
#include "config/camera_config.h"
#include "deep_sleep_manager.h"
#include "peripherals/button_handler.h"
#include "config/board_pins.h"
#include "nvs_manager.h"

#include "Arduino.h"

static QueueHandle_t dataQueue = NULL;
static httpTaskParams httpParams;
static buttonTaskParams buttonParams;
static BootType bootMode;
static WakeType wakeType;
bool triggerSetup = false;
static uint8_t dummy = 1;

namespace INIT {
    static void init_wifi(){
        connectToAP();
    }

    static void init_camera(){
        if (esp_camera_init(&camera_config) != ESP_OK) {
            Serial.println("\nCamera Init Failed");
            return;
        }
        Serial.println("\nCamera Initialized");
    }

    static void init_http_task(){
        
        httpParams.dataQueue = dataQueue;
    
        xTaskCreate(httpTask, "HTTP_Task", 4096, (void*)&httpParams, 1, NULL);
    }

    static void init_button_task(){
        buttonParams.dataQueue = dataQueue;
        buttonParams.button_pin = BTN_PIN;
        buttonParams.cooldown = 5000; //ms
        buttonParams.on_press = DS::reset_ds_timer;
        xTaskCreate(buttonTask, "BTN_TASK", 4096, (void*)&buttonParams, 1, NULL);
        static uint8_t dummy = 1;
    }

    
    void init_setup_mode(){
        Serial.println("Entering setup mode");
        buildWebServer();
    }
    
    void init_normal_mode(){
        if (dataQueue == NULL){
            dataQueue = xQueueCreate(10, sizeof(uint8_t));
        }
        init_wifi();
        init_camera();
        init_http_task();
        init_button_task();
        DS::init_ds_timer();
        Serial.println("Ready! Press the button...");
        
    }
    
    BaseType_t check_for_btn_press(void) {
        const TickType_t timeout_ticks = pdMS_TO_TICKS(9000);
        const TickType_t poll_interval_ticks = pdMS_TO_TICKS(10);
        const TickType_t debounce_ticks = pdMS_TO_TICKS(50);
        
        TickType_t start_ticks = xTaskGetTickCount();

        while ((xTaskGetTickCount() - start_ticks) < timeout_ticks) {
            if (digitalRead(BTN_PIN) == HIGH) {
                vTaskDelay(debounce_ticks);
                if (digitalRead(BTN_PIN) == HIGH) {
                    return pdTRUE;
                }
            }
            vTaskDelay(poll_interval_ticks);
        }
        
        return pdFALSE;
    }

    void init_system(){
        bootMode = DS::get_boot_type();
        if (bootMode == BootType::SLEEP_WAKEUP){
            wakeType = DS::get_wakeup_type();
            if (wakeType == WakeType::PIR){
                Serial.println("Woke up from PIR");
                if (check_for_btn_press() == pdTRUE){
                    Serial.println("Button pressed, continuing system initialization");
                   
                } else {
                    Serial.println("No activity detected returning back to sleep");
                    DS::init_ds();
                    return;
                }
            }
            dataQueue = xQueueCreate(10, sizeof(uint8_t));
            xQueueSend(dataQueue, &dummy, 0);
        } else {
            NvsManager::incrementBootCount();
            triggerSetup = Sys::evaluate_setup_mode();
            Sys::init_restart_manager();
            if (triggerSetup){
                init_setup_mode();
                return;
            }  
        }
        init_normal_mode();
    }
}
