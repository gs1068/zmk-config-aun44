#include <zephyr/ztest.h>

#include "accel.h"

static const struct accel_curve curve = {
    .min_factor = 500,
    .max_factor = 1500,
    .speed_low = 2400,
    .speed_high = 12000,
    .smooth = 1,
};

static const struct accel_curve smoothed = {
    .min_factor = 1000,
    .max_factor = 1000,
    .speed_low = 2400,
    .speed_high = 12000,
    .smooth = 2,
};

#define STEP_MS 8
#define PAUSE_MS (ACCEL_IDLE_MS + 1)

ZTEST(accel, test_遅いときは最小の倍率) {
    zassert_equal(accel_factor(&curve, 0), curve.min_factor);
    zassert_equal(accel_factor(&curve, curve.speed_low), curve.min_factor);
}

ZTEST(accel, test_速いときは最大の倍率) {
    zassert_equal(accel_factor(&curve, curve.speed_high), curve.max_factor);
    zassert_equal(accel_factor(&curve, INT32_MAX), curve.max_factor);
}

ZTEST(accel, test_間は速さに比例する) {
    const int32_t mid = (curve.speed_low + curve.speed_high) / 2;
    zassert_equal(accel_factor(&curve, mid), (curve.min_factor + curve.max_factor) / 2);
}

ZTEST(accel, test_割り切れない分を次に持ち越す) {
    int32_t rem = 0;
    zassert_equal(accel_scale(1, 500, &rem), 0);
    zassert_equal(accel_scale(1, 500, &rem), 1);
    zassert_equal(rem, 0);
}

ZTEST(accel, test_負の向きも同じだけ進む) {
    int32_t rem = 0;
    int32_t total = 0;
    for (int i = 0; i < 10; i++) {
        total += accel_scale(-3, 500, &rem);
    }
    zassert_equal(total, -15);
}

ZTEST(accel, test_動き始めは最小の倍率で端数を捨てる) {
    struct accel_state s;
    accel_init(&curve, &s);
    s.factor = curve.max_factor;
    s.rem_x = 999;
    zassert_equal(accel_apply(&curve, &s, true, 10, false, PAUSE_MS), 5);
}

ZTEST(accel, test_速く回すと倍率が上がる) {
    struct accel_state s;
    accel_init(&curve, &s);
    int64_t now = 0;
    for (int i = 0; i < 10; i++) {
        now += STEP_MS;
        accel_apply(&curve, &s, true, 200, true, now);
    }
    zassert_equal(s.factor, curve.max_factor);
}

ZTEST(accel, test_X_と_Y_に同じ倍率を掛けて向きを保つ) {
    struct accel_state s;
    accel_init(&curve, &s);
    int64_t now = 0;
    int32_t sum_x = 0;
    int32_t sum_y = 0;
    for (int i = 0; i < 20; i++) {
        now += STEP_MS;
        sum_x += accel_apply(&curve, &s, true, 60, false, now);
        sum_y += accel_apply(&curve, &s, false, 30, true, now);
    }
    zassert_within(sum_x, 2 * sum_y, 1);
}

ZTEST(accel, test_ならすと急な動きが2回に分かれる) {
    struct accel_state s;
    accel_init(&smoothed, &s);
    int64_t now = 0;
    int32_t out[3];
    for (int i = 0; i < 3; i++) {
        now += STEP_MS;
        out[i] = accel_apply(&smoothed, &s, true, i == 0 ? 10 : 0, false, now);
        accel_apply(&smoothed, &s, false, 0, true, now);
    }
    zassert_equal(out[0], 5);
    zassert_equal(out[1], 5);
    zassert_equal(out[2], 0);
}

ZTEST(accel, test_ならしても進む量は変わらない) {
    struct accel_state s;
    accel_init(&smoothed, &s);
    int64_t now = 0;
    int32_t total = 0;
    for (int i = 0; i < 20; i++) {
        now += STEP_MS;
        total += accel_apply(&smoothed, &s, true, i < 18 ? 7 : 0, false, now);
        accel_apply(&smoothed, &s, false, 0, true, now);
    }
    zassert_equal(total, 18 * 7);
}

ZTEST(accel, test_止まった後に動き始めても_X_と_Y_が同じだけ進む) {
    struct accel_state s;
    accel_init(&smoothed, &s);
    int64_t now = PAUSE_MS;
    int32_t sum_x = 0;
    int32_t sum_y = 0;
    for (int i = 0; i < 6; i++) {
        const int32_t d = i < 4 ? 10 : 0;
        sum_x += accel_apply(&smoothed, &s, true, d, false, now);
        sum_y += accel_apply(&smoothed, &s, false, d, true, now);
        now += STEP_MS;
    }
    zassert_equal(sum_x, 40);
    zassert_equal(sum_y, 40);
}

ZTEST_SUITE(accel, NULL, NULL, NULL, NULL, NULL);
