#include "deep_sleep_manager.h"
#include "system_control.h"
#include "config/board_pins.h"


#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/timers.h"

static TimerHandle_t DeepSleepTimer = NULL;
static const uint64_t WAKEUP_BITMASK = (1ULL << BTN_PIN)| (1ULL << PIR_PIN);

namespace DS{

    static void DSTimerCallback(TimerHandle_t Timer){
        init_ds();
    }
    
    void init_ds(){
        Serial.println("Timer expired...");
        Serial.println("Initiating system teardown and entering deep sleep...");
        Sys::perform_system_teardown();
        esp_sleep_enable_ext1_wakeup(WAKEUP_BITMASK, ESP_EXT1_WAKEUP_ANY_HIGH);
        esp_deep_sleep_start();
    }

    void init_ds_timer(){
        DeepSleepTimer = xTimerCreate(
            "DeepSleepTimer",
            pdMS_TO_TICKS(10000), // 10 second timer
            pdFALSE, // doesnt repeat
            NULL,
            DSTimerCallback
        );

        if (DeepSleepTimer != NULL) {
            xTimerStart(DeepSleepTimer, 0);
            Serial.println("Timer created and started successfully.");
        } else {
            Serial.println("Failed to create the timer.");
        }
    };

    void reset_ds_timer(){
        if (DeepSleepTimer != NULL) {
            xTimerReset(DeepSleepTimer, 0);
            Serial.println("Timer restarted successfully.");
        } else {
            Serial.println("ERROR: DS timer restarted attempted before initiating...");
        }
    };

    BootType get_boot_type(){
        esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
        if (cause == ESP_SLEEP_WAKEUP_UNDEFINED) {
            Serial.println("COLD BOOT");
            return BootType::COLD_BOOT;
        }
        Serial.println("SLEEP WAKEUP");
        return BootType::SLEEP_WAKEUP;
    }

    WakeType get_wakeup_type(){
        uint64_t mask = esp_sleep_get_ext1_wakeup_status();
        if (mask & (1ULL << BTN_PIN)){
            Serial.println("Woke up from Main Button");
            return WakeType::BUTTON;
        } 
        if (mask & (1ULL << PIR_PIN)) {
            Serial.println("Woke up from PIR");
            return WakeType::PIR;
        } 
    }

    void pause_ds_timer(){
        if (DeepSleepTimer != NULL){
            xTimerStop(DeepSleepTimer, 0);
        }
    }

}