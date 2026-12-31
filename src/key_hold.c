#include "key_hold.h"

static bool waiting(int64_t uptime_ms, bool ready) {
    return !ready && uptime_ms < KEY_HOLD_WINDOW_MS;
}

static bool finish(struct key_hold *h) {
    const bool any = h->held > 0;
    h->over = true;
    h->held = 0;
    return any;
}

enum key_hold_step key_hold_on_key(struct key_hold *h, int64_t uptime_ms, bool ready) {
    if (h->over) {
        return KEY_HOLD_PASS;
    }
    if (waiting(uptime_ms, ready) && h->held < KEY_HOLD_MAX) {
        h->held++;
        return KEY_HOLD_KEEP;
    }
    return finish(h) ? KEY_HOLD_FLUSH_THEN_PASS : KEY_HOLD_PASS;
}

bool key_hold_on_tick(struct key_hold *h, int64_t uptime_ms, bool ready) {
    if (h->over || waiting(uptime_ms, ready)) {
        return false;
    }
    return finish(h);
}
