#ifndef SYSTEM_CONTROL_H
#define SYSTEM_CONTROL_H

#include <ESPAsyncWebServer.h>


namespace Sys{

    void perform_system_teardown();

    void init_restart_manager();

    bool evaluate_setup_mode();

    void register_webserver(AsyncWebServer* server_ptr);

    void request_restart();
}

#endif