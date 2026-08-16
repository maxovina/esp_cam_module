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

    struct DevInfo {
        char serial_no[25];
        uint32_t boot_count;
    };
    
    bool getWifiCredentials(WifiCredentials* creds);
    
    bool getWifiMeta(WifiMeta* meta);
    
    bool getDevInfo(DevInfo* dev_info);

    bool writeWifiCredentials(const WifiCredentials* creds);
    
    bool writeWifiMeta(const WifiMeta* meta);

    bool incrementBootCount();
}



#endif