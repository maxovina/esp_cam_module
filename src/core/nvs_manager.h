#ifndef NVS_MANAGER_H
#define NVS_MANAGER_H

#include <Arduino.h>

namespace NvsManager {
    struct WifiCredentials {
        char ssid[33];
        char password[65];
    };
    
    struct WifiMeta {
        uint8_t bssid[6];
        int32_t channel;
    };
    
    bool getWifiCredentials(WifiCredentials* creds);
    
    bool getWifiMeta(WifiMeta* meta);
    
    bool writeWifiCredentials(const WifiCredentials* creds);
    
    bool writeWifiMeta(const WifiMeta* meta);
}



#endif