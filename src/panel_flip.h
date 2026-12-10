/* nice!view は基板に 180° 回して載る。 LVGL 9 の白黒（I1）は回転に対応していない。 */

#pragma once

#include <stdint.h>

#include <lvgl.h>

/* 最初の描画より前に呼ぶ。 */
void panel_flip_install(lv_display_t *display);

uint8_t panel_flip_bits(uint8_t b);
