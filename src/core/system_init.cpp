#include "system_init.h"

#include "system_control.h"
#include "network/http_server.h"
#include "network/http_task.h"
#include "network/wifi_connect.h"
#include "config/camera_config.h"
#include "deep_sleep_manager.h"
#include "peripherals/button_handler.h"
#include "config/board_pins.h"

#include "Arduino.h"

static QueueHandle_t dataQueue;
static httpTaskParams httpParams;
static buttonTaskParams buttonParams;
static BootType bootMode;
bool triggerSetup = false;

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
    }

    void init_system(){
        bootMode = DS::get_boot_type();
        if (bootMode == BootType::SLEEP_WAKEUP){
            DS::init_ds_timer();
            
        }
        triggerSetup = Sys::evaluate_setup_mode();
        Sys::init_restart_manager();
        if (triggerSetup){
            init_setup_mode();
        } else {
            init_normal_mode();
        }
    }

    void init_setup_mode(){
        Serial.println("Entering setup mode");
        buildWebServer();
    }

    void init_normal_mode(){
        dataQueue = xQueueCreate(10, sizeof(uint8_t));
        init_wifi();
        init_camera();
        init_http_task();
        init_button_task();
        DS::init_ds_timer();
        Serial.println("Ready! Press the button...");

    }
}