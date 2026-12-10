/* 組み立て途中の確認の nice!view。 はんだを目で確かめる市松模様を 1 秒ごとに反転する */

#include <zephyr/kernel.h>

#include <zmk/display.h>

#include "check_screen.h"
#include "splash_panel.h"
#include "status_scenes.h"

#define SQUARE 4
#define FLIP_MS 1000

static bool inverted;

static void draw(struct splash_canvas *c) {
    canvas_clear(c, false);
    for (int y = 0; y < SPLASH_HEIGHT; y++) {
        for (int x = 0; x < SPLASH_WIDTH; x++) {
            canvas_set(c, x, y, ((x / SQUARE) + (y / SQUARE)) % 2 == 0);
        }
    }
    canvas_frame(c, 0, 0, SPLASH_WIDTH, SPLASH_HEIGHT);
    if (inverted) {
        canvas_invert(c);
    }
}

static void flip(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(flip_work, flip);

static void flip(struct k_work *work) {
    splash_panel_draw(draw);
    inverted = !inverted;
    k_work_reschedule_for_queue(zmk_display_work_q(), &flip_work, K_MSEC(FLIP_MS));
}

lv_obj_t *check_screen_start(void) {
    lv_obj_t *screen = status_scenes_blank();
    k_work_reschedule_for_queue(zmk_display_work_q(), &flip_work, K_MSEC(FLIP_MS));
    return screen;
}
