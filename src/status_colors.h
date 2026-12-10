#pragma once

#include <lvgl.h>

/* nice!view は MONO01（1 = 白）で、LVGL の黒がパネルの白になる。 名前を付け替える */
#define PANEL_WHITE lv_color_black()
#define PANEL_BLACK lv_color_white()
