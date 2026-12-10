#include <string.h>

#include <zephyr/ztest.h>

#include "splash.h"
#include "splash_parts.h"

#define VERSION "v0.2.0"
#define LONG_VERSION "v0.2.0-123-gabcdef1-dirty-and-more"
#define VERSION_TOP 40
#define EDGE 4

static struct splash_canvas frame, expect;

static void card(struct splash_canvas *c, const char *version) {
    struct splash_box name = splash_name_place();
    canvas_clear(c, false);
    splash_name(c, name.left, name.top, true);
    splash_version(c, version, 1.0f, 0.0f);
}

ZTEST(splash, test_当たりは44回に1回) {
    int jackpots = 0;
    for (uint32_t r = 0; r < SPLASH_JACKPOT_ODDS * 100; r++) {
        jackpots += splash_pick(r) == SPLASH_JACKPOT;
    }
    zassert_equal(jackpots, 100);
}

ZTEST(splash, test_ふだんの演出はどれも出る) {
    bool seen[SPLASH_ORDINARY_COUNT] = {0};
    for (uint32_t r = 1; r < SPLASH_JACKPOT_ODDS * SPLASH_ORDINARY_COUNT * 2; r++) {
        enum splash_opening o = splash_pick(r);
        if (o != SPLASH_JACKPOT) {
            seen[o] = true;
        }
    }
    for (int o = 0; o < SPLASH_ORDINARY_COUNT; o++) {
        zassert_true(seen[o], "%d が出ない", o);
    }
}

ZTEST(splash, test_どの演出も最後は名前と版がそろう) {
    card(&expect, VERSION);
    for (int o = 0; o < SPLASH_OPENING_COUNT; o++) {
        for (int ms = 0; ms <= splash_length_ms(o) + SPLASH_HOLD_MS; ms += SPLASH_FRAME_MS) {
            splash_draw(&frame, o, ms, VERSION);
        }
        splash_draw(&frame, o, splash_length_ms(o), VERSION);
        bool ink = o != SPLASH_JACKPOT;
        for (int y = 0; y < SPLASH_HEIGHT; y++) {
            for (int x = 0; x < SPLASH_WIDTH; x++) {
                if (canvas_get(&expect, x, y)) {
                    zassert_equal(canvas_get(&frame, x, y), ink, "%d: (%d, %d)", o, x, y);
                }
            }
        }
    }
}

ZTEST(splash, test_長い版は画面の幅で切る) {
    splash_draw(&frame, SPLASH_BALL, splash_length_ms(SPLASH_BALL), LONG_VERSION);
    for (int y = VERSION_TOP; y < SPLASH_HEIGHT; y++) {
        for (int x = 0; x < EDGE; x++) {
            zassert_false(canvas_get(&frame, x, y));
            zassert_false(canvas_get(&frame, SPLASH_WIDTH - 1 - x, y));
        }
    }
}

static int ink_count(const struct splash_canvas *c, int from_x, int to_x) {
    int n = 0;
    for (int y = 0; y < SPLASH_HEIGHT; y++) {
        for (int x = from_x; x < to_x; x++) {
            n += canvas_get(c, x, y);
        }
    }
    return n;
}

ZTEST(splash, test_離す演出は何も残さずに終わる) {
    splash_draw(&frame, SPLASH_PART, 0, VERSION);
    zassert_true(ink_count(&frame, 0, SPLASH_WIDTH) > 0);
    splash_draw(&frame, SPLASH_PART, splash_length_ms(SPLASH_PART), VERSION);
    zassert_equal(ink_count(&frame, 0, SPLASH_WIDTH), 0);
}

ZTEST(splash, test_寄る演出は何も無い所から左右に1字ずつ並ぶ) {
    splash_draw(&frame, SPLASH_MEET, 0, VERSION);
    zassert_equal(ink_count(&frame, 0, SPLASH_WIDTH), 0);
    splash_draw(&frame, SPLASH_MEET, splash_length_ms(SPLASH_MEET), VERSION);
    zassert_true(ink_count(&frame, 0, SPLASH_WIDTH / 2) > 0);
    zassert_true(ink_count(&frame, SPLASH_WIDTH / 2, SPLASH_WIDTH) > 0);
}

ZTEST(splash, test_離す演出は寄る演出の終わりの絵から始まる) {
    splash_draw(&frame, SPLASH_PART, 0, VERSION);
    splash_draw(&expect, SPLASH_MEET, splash_length_ms(SPLASH_MEET), VERSION);
    zassert_mem_equal(frame.rows, expect.rows, sizeof(frame.rows));
}

ZTEST(splash, test_同じ時刻なら同じ絵) {
    for (int o = 0; o < SPLASH_SCENE_COUNT; o++) {
        int mid = splash_length_ms(o) / 2;
        splash_draw(&frame, o, mid, VERSION);
        splash_draw(&expect, o, splash_length_ms(o), VERSION);
        splash_draw(&expect, o, mid, VERSION);
        zassert_mem_equal(frame.rows, expect.rows, sizeof(frame.rows), "%d", o);
    }
}

ZTEST_SUITE(splash, NULL, NULL, NULL, NULL, NULL);
