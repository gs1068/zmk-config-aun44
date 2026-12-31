#include <zephyr/ztest.h>

#include "key_hold.h"

#define EARLY 100

ZTEST(key_hold, test_つながる前に押したキーは預かる) {
    struct key_hold h = {0};
    zassert_equal(key_hold_on_key(&h, EARLY, false), KEY_HOLD_KEEP);
    zassert_equal(key_hold_on_key(&h, EARLY, false), KEY_HOLD_KEEP);
    zassert_false(key_hold_on_tick(&h, EARLY, false));
}

ZTEST(key_hold, test_つながったら預かった分を流す) {
    struct key_hold h = {0};
    key_hold_on_key(&h, EARLY, false);
    zassert_true(key_hold_on_tick(&h, EARLY, true));
    zassert_equal(key_hold_on_key(&h, EARLY, false), KEY_HOLD_PASS);
}

ZTEST(key_hold, test_流す前の次のキーは預かった分の後ろに並ぶ) {
    struct key_hold h = {0};
    key_hold_on_key(&h, EARLY, false);
    zassert_equal(key_hold_on_key(&h, EARLY, true), KEY_HOLD_FLUSH_THEN_PASS);
    zassert_false(key_hold_on_tick(&h, EARLY, true));
}

ZTEST(key_hold, test_つながったあとは預からない) {
    struct key_hold h = {0};
    zassert_equal(key_hold_on_key(&h, EARLY, true), KEY_HOLD_PASS);
    zassert_equal(key_hold_on_key(&h, EARLY, false), KEY_HOLD_PASS);
}

ZTEST(key_hold, test_起動から時間がたてばつながらなくても流す) {
    struct key_hold h = {0};
    key_hold_on_key(&h, EARLY, false);
    zassert_false(key_hold_on_tick(&h, KEY_HOLD_WINDOW_MS - 1, false));
    zassert_true(key_hold_on_tick(&h, KEY_HOLD_WINDOW_MS, false));
    zassert_equal(key_hold_on_key(&h, KEY_HOLD_WINDOW_MS, false), KEY_HOLD_PASS);
}

ZTEST(key_hold, test_預かれる数を超えたら溜めた分ごと流す) {
    struct key_hold h = {0};
    for (int i = 0; i < KEY_HOLD_MAX; i++) {
        zassert_equal(key_hold_on_key(&h, EARLY, false), KEY_HOLD_KEEP);
    }
    zassert_equal(key_hold_on_key(&h, EARLY, false), KEY_HOLD_FLUSH_THEN_PASS);
}

ZTEST_SUITE(key_hold, NULL, NULL, NULL, NULL, NULL);
