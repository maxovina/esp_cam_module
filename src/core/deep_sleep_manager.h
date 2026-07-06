#ifndef DEEP_SLEEP_MANAGER_H
#define DEEP_SLEEP_MANAGER_H

enum class BootType {
    COLD_BOOT,
    SLEEP_WAKEUP
};

namespace DS{
    void init_ds_timer();
    void reset_ds_timer();
    BootType get_boot_type();
    void handle_wakeup();
}

#endif