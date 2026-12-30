/* 画面の部品を作る道具（主画面と調整の表示で共有する）。 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <lvgl.h>

#define STATUS_BALL_SIZE 9
#define STATUS_BALL_GAP 4

/* 「あ」「↔」「↕」だけを持つ 13 px の字（src/status_font.c） */
LV_FONT_DECLARE(status_font_kana);
lv_obj_t *status_label(lv_obj_t *parent, const lv_font_t *font, lv_coord_t x, lv_coord_t y);
lv_obj_t *status_box(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h);
lv_obj_t *status_ball_mark(lv_obj_t *parent, lv_coord_t x, lv_coord_t y);
void status_set_visible(lv_obj_t *obj, bool visible);
