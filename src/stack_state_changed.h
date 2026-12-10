#pragma once

#include <stdbool.h>

#include <zmk/event_manager.h>

struct aun44_stack_state_changed {
    bool stacked;
};

ZMK_EVENT_DECLARE(aun44_stack_state_changed);
