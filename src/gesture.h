/* 転がした向きを 1 回転がすごとに 1 回返す。 止めて idle_ms たつと次を受ける。
   出したあとの quiet 以下の動き（惰性）は止まっているとみなす。 */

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
    int32_t quiet;
};

struct gesture_state {
    int64_t last_ms;
    int32_t x;
    int32_t y;
    bool fired;
};

void gesture_reset(struct gesture_state *state);

void gesture_feed(const struct gesture_config *config, struct gesture_state *state, bool is_x,
                  int32_t value, int64_t now_ms);

/* 届いていれば向きを返し、次に止まるまで返さない */
enum gesture_dir gesture_take(const struct gesture_config *config, struct gesture_state *state,
                              int64_t now_ms);
