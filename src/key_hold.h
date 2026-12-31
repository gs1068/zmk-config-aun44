/* 起きた直後、送り先とつながる前に押したキーを預かり、つながったら順に流す。 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#define KEY_HOLD_MAX 16
#define KEY_HOLD_WINDOW_MS 10000

struct key_hold {
    uint8_t held;
    bool over;
};

enum key_hold_step {
    KEY_HOLD_PASS,
    KEY_HOLD_KEEP,
    KEY_HOLD_FLUSH_THEN_PASS,
};

enum key_hold_step key_hold_on_key(struct key_hold *h, int64_t uptime_ms, bool ready);
/* true なら預かった分を全部流す */
bool key_hold_on_tick(struct key_hold *h, int64_t uptime_ms, bool ready);
