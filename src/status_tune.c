#include <zephyr/sys/util.h>

#include "panel_window.h"
#include "status_colors.h"
#include "status_parts.h"
#include "status_tune.h"

#define TITLE_Y 9
#define DIVIDER_Y 27
#define ROW_Y 30
#define ROW_PITCH 15
#define VALUE_X 28

enum axis { AXIS_X, AXIS_Y, AXIS_COUNT };

static lv_obj_t *panel;
static lv_obj_t *values[AXIS_COUNT];

static lv_obj_t *right_label(lv_obj_t *parent, const char *text, lv_coord_t y) {
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_label_set_text(label, text);
    lv_obj_align(label, LV_ALIGN_TOP_RIGHT, -PANEL_MARGIN, y);
    return label;
}

/* 画面を替えず主画面の上を覆う。 替えると起動の演出や重ねたときの絵と取り合う */
void status_tune_create(lv_obj_t *screen) {
    static const char *const arrows[AXIS_COUNT] = {"↔", "↕"};
    static const char *const keys[AXIS_COUNT] = {"A -  + D", "S -  + W"};

    panel = status_box(screen, 0, 0, LV_HOR_RES, LV_VER_RES);
    lv_obj_set_style_bg_color(panel, PANEL_WHITE, LV_PART_MAIN);

    status_ball_mark(panel, PANEL_MARGIN, TITLE_Y + 3);
    lv_obj_t *title = status_label(panel, &lv_font_montserrat_12,
                                   PANEL_MARGIN + STATUS_BALL_SIZE + STATUS_BALL_GAP, TITLE_Y);
    lv_label_set_text(title, "SPEED");
    right_label(panel, "R reset  F done", TITLE_Y + 2);
    status_box(panel, PANEL_MARGIN, DIVIDER_Y, LV_HOR_RES - 2 * PANEL_MARGIN, 1);

    for (int i = 0; i < AXIS_COUNT; i++) {
        const lv_coord_t y = ROW_Y + i * ROW_PITCH;
        values[i] = status_label(panel, &lv_font_montserrat_12, VALUE_X, y);
        lv_label_set_text(values[i], "100%");
        /* ↔ は ↕ より背が低い。 字の高さの中ほどにそろえる */
        lv_obj_t *arrow = lv_label_create(panel);
        lv_obj_set_style_text_font(arrow, &status_font_kana, LV_PART_MAIN);
        lv_label_set_text(arrow, arrows[i]);
        lv_obj_update_layout(values[i]);
        lv_obj_align_to(arrow, values[i], LV_ALIGN_OUT_LEFT_MID, PANEL_MARGIN - VALUE_X, 0);
        lv_obj_set_x(arrow, PANEL_MARGIN);
        right_label(panel, keys[i], y + 1);
    }
    status_set_visible(panel, false);
}

void status_tune_show(bool visible) { status_set_visible(panel, visible); }

void status_tune_set(uint16_t pct_x, uint16_t pct_y) {
    lv_label_set_text_fmt(values[AXIS_X], "%u%%", pct_x);
    lv_label_set_text_fmt(values[AXIS_Y], "%u%%", pct_y);
}
