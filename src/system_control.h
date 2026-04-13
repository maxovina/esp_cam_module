#ifndef SYSTEM_CONTROL_H
#define SYSTEM_CONTROL_H

#include <ESPAsyncWebServer.h>

namespace Sys{
    void init_restart_manager();

    void register_webserver(AsyncWebServer* server_ptr);

    void request_restart();
}

#endif