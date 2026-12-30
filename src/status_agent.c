#include <zephyr/sys/util.h>

#include <lvgl.h>

#include "panel_window.h"
#include "status_agent.h"
#include "status_colors.h"
#include "status_parts.h"

#define BAR_HEIGHT 16
#define PAD 3
#define GAP 4

static const char *const KIND_TEXT[] = {
    [STATUS_AGENT_OTHER] = "Claude 待ち",
    [STATUS_AGENT_ALLOW] = "Claude 許可待ち",
    [STATUS_AGENT_TURN] = "Claude 返事待ち",
};

static lv_obj_t *bar;
static lv_obj_t *kind_label;
static lv_obj_t *repo_label;

void status_agent_create(lv_obj_t *screen, lv_coord_t y) {
    const lv_coord_t width = LV_HOR_RES - 2 * PANEL_MARGIN;

    bar = status_box(screen, PANEL_MARGIN, y, width, BAR_HEIGHT);
    kind_label = status_label(bar, &status_font_kana, PAD, 1);
    lv_obj_set_style_text_color(kind_label, PANEL_WHITE, LV_PART_MAIN);

    repo_label = status_label(bar, &lv_font_montserrat_12, 0, 1);
    lv_obj_set_style_text_color(repo_label, PANEL_WHITE, LV_PART_MAIN);
    lv_obj_set_style_text_align(repo_label, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
    lv_label_set_long_mode(repo_label, LV_LABEL_LONG_DOT);
    status_set_visible(bar, false);
}

void status_agent_show(const struct status_agent_entry *entry) {
    if (entry == NULL) {
        status_set_visible(bar, false);
        return;
    }
    const uint8_t kind = entry->kind < ARRAY_SIZE(KIND_TEXT) ? entry->kind : STATUS_AGENT_OTHER;
    lv_label_set_text(kind_label, KIND_TEXT[kind]);
    lv_obj_update_layout(kind_label);

    const lv_coord_t width = LV_HOR_RES - 2 * PANEL_MARGIN;
    const lv_coord_t repo_x = PAD + lv_obj_get_width(kind_label) + GAP;
    lv_obj_set_x(repo_label, repo_x);
    lv_obj_set_width(repo_label, width - repo_x - PAD);
    lv_label_set_text(repo_label, entry->repo);
    status_set_visible(bar, true);
}
