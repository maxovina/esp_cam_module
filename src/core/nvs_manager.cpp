#include "nvs_manager.h"
#include <Preferences.h>

static Preferences prefs;
namespace NvsManager {
    bool getWifiCredentials(WifiCredentials* creds) {
        if (creds == nullptr) return false;
        
        if (!prefs.begin("wifi-creds", true)) return false;

        size_t ssidLen = prefs.getString("ssid", creds->ssid, sizeof(creds->ssid));
        prefs.getString("pass", creds->password, sizeof(creds->password));

        prefs.end();
        
        return (ssidLen > 0);
    }

    bool getWifiMeta(WifiMeta* meta) {
        if (meta == nullptr) return false;
        
        if (!prefs.begin("wifi-meta", true)) return false;

        size_t bytesRead = prefs.getBytes("bssid", meta->bssid, sizeof(meta->bssid));
        
        meta->channel = prefs.getInt("channel", 0);

        prefs.end();
        
        return (bytesRead == sizeof(meta->bssid));
    }

    bool writeWifiCredentials(const WifiCredentials* creds){
        if (creds == nullptr) return false;

        if (!prefs.begin("wifi-creds", false)) return false;
        prefs.putString("ssid", creds->ssid);
        prefs.putString("pass", creds->password);
        prefs.end();

        if (prefs.begin("wifi-meta", false)) {
            prefs.clear(); 
            prefs.end();
        }

        return true;
    }

    bool writeWifiMeta(const WifiMeta* meta){
        if (meta == nullptr) return false;

        if (!prefs.begin("wifi-meta", false)) return false;
        prefs.putInt("channel", meta->channel);
        prefs.putBytes("bssid", meta->bssid, sizeof(meta->bssid));
        prefs.end();

        return true;
    }

    bool getDevInfo(DevInfo* dev_info){
        if (dev_info == nullptr) return false;

        if (!prefs.begin("dev-info", true)) return false;

        size_t serialNoLen = prefs.getString("serial_no", dev_info->serial_no, sizeof(dev_info->serial_no));

        bool bootCountExists = prefs.isKey("boot_count");
        dev_info->boot_count = prefs.getUInt("boot_count", 0);

        prefs.end();
        
        return (serialNoLen > 0 && bootCountExists);

    }

    bool incrementBootCount(){
        if (!prefs.begin("dev-info", false)) return false;

        uint32_t currentCount = prefs.getUInt("boot_count", 0);
        size_t bytesStored = prefs.putUInt("boot_count", ++currentCount);

        prefs.end();
        return bytesStored > 0;
    }
}