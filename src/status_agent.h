/* AI のエージェントが人を待っている間、主画面の下の段（電池）と交互に 1 行の帯を出す。 */

#pragma once

#include <stdint.h>

#include <lvgl.h>

#define STATUS_AGENT_ENTRIES 4
#define STATUS_AGENT_REPO_MAX 24

enum status_agent_kind {
    STATUS_AGENT_OTHER,
    STATUS_AGENT_ALLOW,
    STATUS_AGENT_TURN,
};

struct status_agent_entry {
    uint8_t kind;
    char repo[STATUS_AGENT_REPO_MAX];
};

void status_agent_create(lv_obj_t *screen, lv_coord_t y);
/* NULL なら隠して電池を見せる */
void status_agent_show(const struct status_agent_entry *entry);
