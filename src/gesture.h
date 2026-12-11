/* キーを押さえたままボールを転がした向きを、1 回転がすごとに 1 回だけ返す。
   止めて idle_ms たったら次の 1 回を受ける。 押さえ続けて転がし続けても 2 回目は出さない。 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/* 並びは bindings の順（右・左・上・下） */
enum gesture_dir {
    GESTURE_NONE = -1,
    GESTURE_RIGHT,
    GESTURE_LEFT,
    GESTURE_UP,
    GESTURE_DOWN,
};

struct gesture_config {
    int32_t threshold;
    int32_t idle_ms;
};

struct gesture_state {
    int64_t last_ms;
    int32_t x;
    int32_t y;
    bool fired;
};

void gesture_reset(struct gesture_state *state);

enum gesture_dir gesture_feed(const struct gesture_config *config, struct gesture_state *state,
                              bool is_x, int32_t value, int64_t now_ms);
