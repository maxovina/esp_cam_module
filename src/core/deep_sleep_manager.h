#ifndef DEEP_SLEEP_MANAGER_H
#define DEEP_SLEEP_MANAGER_H

enum class BootType {
    COLD_BOOT,
    SLEEP_WAKEUP
};

enum class WakeType {
    PIR,
    BUTTON
};

namespace DS{
    void init_ds_timer();
    void reset_ds_timer();
    BootType get_boot_type();
    WakeType get_wakeup_type();
    void pause_ds_timer();
    void init_ds();
}

#endif