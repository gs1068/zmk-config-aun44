#pragma once

#include <lvgl.h>

#include "splash.h"

/* screen は何も載せない LVGL の画面にする（LVGL が描き直すと送った絵が上書きされる）。 */
void splash_panel_start(lv_obj_t *screen, void (*done)(void));
/* 1 枚だけすぐ送る。 表示の作業キューの上で呼ぶ */
void splash_panel_still(enum splash_opening scene);
/* 1 枚を描かせてすぐ送る。 表示の作業キューの上で呼ぶ */
void splash_panel_draw(void (*draw)(struct splash_canvas *c));
void splash_panel_play(lv_obj_t *screen, enum splash_opening scene, int hold_ms,
                       void (*done)(void));
