#include <zephyr/ztest.h>

#include "gesture.h"

static const struct gesture_config config = {.threshold = 100, .idle_ms = 200};

#define STEP_MS 15

static enum gesture_dir roll(struct gesture_state *s, int32_t x, int32_t y, int steps,
                             int64_t *now) {
    enum gesture_dir got = GESTURE_NONE;
    for (int i = 0; i < steps; i++) {
        *now += STEP_MS;
        enum gesture_dir a = gesture_feed(&config, s, true, x, *now);
        enum gesture_dir b = gesture_feed(&config, s, false, y, *now);
        if (got == GESTURE_NONE) {
            got = a != GESTURE_NONE ? a : b;
        }
    }
    return got;
}

static int count(struct gesture_state *s, int32_t x, int32_t y, int steps, int64_t *now) {
    int n = 0;
    for (int i = 0; i < steps; i++) {
        *now += STEP_MS;
        n += gesture_feed(&config, s, true, x, *now) != GESTURE_NONE;
        n += gesture_feed(&config, s, false, y, *now) != GESTURE_NONE;
    }
    return n;
}

ZTEST(gesture, test_四つの向き) {
    struct gesture_state s;
    int64_t now = 0;
    gesture_reset(&s);
    zassert_equal(roll(&s, 20, 0, 10, &now), GESTURE_RIGHT);
    now += config.idle_ms + 1;
    zassert_equal(roll(&s, -20, 0, 10, &now), GESTURE_LEFT);
    now += config.idle_ms + 1;
    zassert_equal(roll(&s, 0, -20, 10, &now), GESTURE_UP);
    now += config.idle_ms + 1;
    zassert_equal(roll(&s, 0, 20, 10, &now), GESTURE_DOWN);
}

ZTEST(gesture, test_届かなければ押さない) {
    struct gesture_state s;
    int64_t now = 0;
    gesture_reset(&s);
    zassert_equal(roll(&s, 10, 0, 9, &now), GESTURE_NONE);
}

ZTEST(gesture, test_斜めは大きい方の向き) {
    struct gesture_state s;
    int64_t now = 0;
    gesture_reset(&s);
    zassert_equal(roll(&s, 8, -20, 10, &now), GESTURE_UP);
}

ZTEST(gesture, test_転がし続けても1回だけ) {
    struct gesture_state s;
    int64_t now = 0;
    gesture_reset(&s);
    zassert_equal(count(&s, 20, 0, 100, &now), 1);
}

ZTEST(gesture, test_止めたら次の1回を受ける) {
    struct gesture_state s;
    int64_t now = 0;
    gesture_reset(&s);
    zassert_equal(count(&s, 20, 0, 10, &now), 1);
    now += config.idle_ms + 1;
    zassert_equal(count(&s, 20, 0, 10, &now), 1);
}

ZTEST(gesture, test_止める前の端数は持ち越さない) {
    struct gesture_state s;
    int64_t now = 0;
    gesture_reset(&s);
    roll(&s, 90, 0, 1, &now);
    now += config.idle_ms + 1;
    zassert_equal(roll(&s, 20, 0, 1, &now), GESTURE_NONE);
}

ZTEST_SUITE(gesture, NULL, NULL, NULL, NULL, NULL);
