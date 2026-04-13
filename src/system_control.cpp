#include "system_control.h"
#include <WiFi.h>

static AsyncWebServer* web_server = nullptr;
static TaskHandle_t restart_task_handle = NULL;

namespace Sys{
    static void restart_execution_task(void* pvParameters) {
        // Wait indefinitely for a notification
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        // Execute teardown
        if (web_server != nullptr) {
            web_server->end();
        }
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
        vTaskDelay(pdMS_TO_TICKS(500));
        esp_restart();
    }

    void register_webserver(AsyncWebServer* server_ptr){
        web_server = server_ptr;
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
    }
}

