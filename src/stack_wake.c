#include "stack_wake.h"

enum stack_arm stack_arm_for_sleep(bool stacked) {
    return stacked ? STACK_ARM_APART : STACK_ARM_STACKED;
}

bool stack_edge_reboots(bool sleeping) { return sleeping; }

bool stack_sleep_due(bool stacked, bool usb) { return stacked && !usb; }

bool stack_guard_due(bool touched, bool stacked, bool usb) { return !touched && !stacked && !usb; }
