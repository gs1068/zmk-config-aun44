#include <zephyr/ztest.h>

#include "split_ladder.h"

#define BASE_INTERVAL 12
#define BASE_LATENCY 15

ZTEST(split_ladder, test_触った直後はいちばん短い段) {
    zassert_equal(split_ladder_pick(0), 0);
    zassert_equal(split_ladder_pick(split_ladder_starts_ms(1) - 1), 0);
}

ZTEST(split_ladder, test_段の始まりの時刻でその段に入る) {
    for (int i = 1; i < SPLIT_LADDER_STAGES; i++) {
        zassert_equal(split_ladder_pick(split_ladder_starts_ms(i)), i);
        zassert_equal(split_ladder_pick(split_ladder_starts_ms(i) - 1), i - 1);
    }
}

ZTEST(split_ladder, test_放っておいてもいちばん長い段で止まる) {
    zassert_equal(split_ladder_pick(INT64_MAX), SPLIT_LADDER_STAGES - 1);
}

ZTEST(split_ladder, test_最初の段は元の間隔のまま) {
    struct split_stage s = split_ladder_at(0, BASE_INTERVAL, BASE_LATENCY);
    zassert_equal(s.interval, BASE_INTERVAL);
    zassert_equal(s.latency, BASE_LATENCY);
}

ZTEST(split_ladder, test_段が進むほど間隔は伸びる) {
    for (int i = 1; i < SPLIT_LADDER_STAGES; i++) {
        struct split_stage prev = split_ladder_at(i - 1, BASE_INTERVAL, BASE_LATENCY);
        struct split_stage s = split_ladder_at(i, BASE_INTERVAL, BASE_LATENCY);
        zassert_true(s.interval > prev.interval);
        zassert_true(split_ladder_starts_ms(i) > split_ladder_starts_ms(i - 1));
    }
}

ZTEST(split_ladder, test_相手が黙ってよい時間は元より長くならない) {
    int base = BASE_INTERVAL * BASE_LATENCY;
    for (int i = 0; i < SPLIT_LADDER_STAGES; i++) {
        struct split_stage s = split_ladder_at(i, BASE_INTERVAL, BASE_LATENCY);
        zassert_true(s.interval * s.latency <= base);
    }
}

ZTEST(split_ladder, test_いちばん長い段は決めた倍率) {
    struct split_stage s = split_ladder_at(SPLIT_LADDER_STAGES - 1, BASE_INTERVAL, BASE_LATENCY);
    zassert_equal(s.interval, SPLIT_LADDER_LONGEST * BASE_INTERVAL);
}

ZTEST_SUITE(split_ladder, NULL, NULL, NULL, NULL, NULL);
