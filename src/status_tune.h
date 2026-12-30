/* ボールの速さを変えている間（TUNE のレイヤー）に主画面を覆う表示。 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <lvgl.h>

void status_tune_create(lv_obj_t *screen);
void status_tune_show(bool visible);
/* 出荷時の値を 100 とした割合 */
void status_tune_set(uint16_t pct_x, uint16_t pct_y);
