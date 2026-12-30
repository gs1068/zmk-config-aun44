#include <lvgl.h>

#include "status_colors.h"
#include "status_parts.h"

lv_obj_t *status_label(lv_obj_t *parent, const lv_font_t *font, lv_coord_t x, lv_coord_t y) {
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_pos(label, x, y);
    return label;
}

lv_obj_t *status_box(lv_obj_t *parent, lv_coord_t x, lv_coord_t y, lv_coord_t w, lv_coord_t h) {
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, w, h);
    lv_obj_set_style_bg_color(box, PANEL_BLACK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, LV_PART_MAIN);
    return box;
}

lv_obj_t *status_ball_mark(lv_obj_t *parent, lv_coord_t x, lv_coord_t y) {
    lv_obj_t *ball = status_box(parent, x, y, STATUS_BALL_SIZE, STATUS_BALL_SIZE);
    lv_obj_set_style_bg_opa(ball, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_color(ball, PANEL_BLACK, LV_PART_MAIN);
    lv_obj_set_style_border_width(ball, 2, LV_PART_MAIN);
    lv_obj_set_style_radius(ball, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    return ball;
}

void status_set_visible(lv_obj_t *obj, bool visible) {
    if (visible) {
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}
