#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <zmk/event_manager.h>

struct aun44_ball_state_changed {
    uint16_t cpi_x;
    uint16_t cpi_y;
    /* 出荷時の値を 100 とした割合 */
    uint16_t pct_x;
    uint16_t pct_y;
};

ZMK_EVENT_DECLARE(aun44_ball_state_changed);

struct aun44_ball_state_changed aun44_ball_state(void);
