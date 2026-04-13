#include "nvs_manager.h"
#include <Preferences.h>

static Preferences prefs;
namespace NvsManager {
    bool getWifiCredentials(WifiCredentials* creds) {
        if (creds == nullptr) return false;
        
        // Open in read-only mode
        if (!prefs.begin("wifi-creds", true)) return false;

        // getString returns the number of characters read.
        // Providing sizeof() prevents overwriting the struct boundaries.
        size_t ssidLen = prefs.getString("ssid", creds->ssid, sizeof(creds->ssid));
        prefs.getString("pass", creds->password, sizeof(creds->password));

        prefs.end();
        
        // A valid configuration must have an SSID. A password may theoretically be empty.
        return (ssidLen > 0);
    }

    bool getWifiMeta(WifiMeta* meta) {
        if (meta == nullptr) return false;
        
        if (!prefs.begin("wifi-meta", true)) return false;

        // getBytes requires the buffer pointer and its maximum length.
        // It returns the number of bytes successfully copied.
        size_t bytesRead = prefs.getBytes("bssid", meta->bssid, sizeof(meta->bssid));
        
        // getInt requires a default value (0) if the key does not exist.
        meta->channel = prefs.getInt("channel", 0);

        prefs.end();
        
        // Validate that exactly 6 bytes (a full MAC address) were retrieved.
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
}