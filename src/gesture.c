#include "gesture.h"

#include <stdlib.h>

void gesture_reset(struct gesture_state *state) { *state = (struct gesture_state){0}; }

static enum gesture_dir dominant(int32_t x, int32_t y) {
    if (abs(x) >= abs(y)) {
        return x > 0 ? GESTURE_RIGHT : GESTURE_LEFT;
    }
    /* 画面の座標なので y は下が正 */
    return y > 0 ? GESTURE_DOWN : GESTURE_UP;
}

void gesture_feed(const struct gesture_config *config, struct gesture_state *state, bool is_x,
                  int32_t value, int64_t now_ms) {
    if (now_ms - state->last_ms > config->idle_ms) {
        gesture_reset(state);
    }
    if (state->fired) {
        if (abs(value) > config->quiet) {
            state->last_ms = now_ms;
        }
        return;
    }
    state->last_ms = now_ms;
    if (is_x) {
        state->x += value;
    } else {
        state->y += value;
    }
}

enum gesture_dir gesture_take(const struct gesture_config *config, struct gesture_state *state,
                              int64_t now_ms) {
    if (now_ms - state->last_ms > config->idle_ms) {
        gesture_reset(state);
    }
    if (state->fired || (abs(state->x) < config->threshold && abs(state->y) < config->threshold)) {
        return GESTURE_NONE;
    }
    state->fired = true;
    return dominant(state->x, state->y);
}
