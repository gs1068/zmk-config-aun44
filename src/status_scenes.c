#include <zephyr/drivers/hwinfo.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/display.h>
#include <zmk/event_manager.h>

#include "splash_panel.h"
#include "stack_state_changed.h"
#include "status_colors.h"
#include "status_scenes.h"

LOG_MODULE_DECLARE(aun44_status, CONFIG_ZMK_LOG_LEVEL);

/* 寝る通知が来るまで寄った絵のまま待つ */
#define MEET_HOLD_MS 3000

static lv_obj_t *main_screen;
static lv_obj_t *scene_screen;

lv_obj_t *status_scenes_blank(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, PANEL_WHITE, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_text_color(screen, PANEL_BLACK, LV_PART_MAIN);
    return screen;
}

static void show_main(void) {
    if (scene_screen == NULL) {
        return;
    }
    if (lv_scr_act() == scene_screen) {
        lv_scr_load(main_screen);
    }
    lv_obj_delete(scene_screen);
    scene_screen = NULL;
}

static bool woke_from_sleep(void) {
#if IS_ENABLED(CONFIG_HWINFO)
    uint32_t cause;
    return hwinfo_get_reset_cause(&cause) == 0 && (cause & RESET_LOW_POWER_WAKE) != 0;
#else
    return false; /* 模擬（nrf52_bsim）にはリセットの理由が無い */
#endif
}

lv_obj_t *status_scenes_start(lv_obj_t *main) {
    main_screen = main;
    scene_screen = status_scenes_blank();
    if (woke_from_sleep()) {
        LOG_DBG("screen: woke from sleep");
        splash_panel_play(scene_screen, SPLASH_PART, 0, show_main);
    } else {
        splash_panel_start(scene_screen, show_main);
    }
    return scene_screen;
}

#if IS_ENABLED(CONFIG_AUN44_STACK_SLEEP)

static atomic_t stacked;

static void stack_show(struct k_work *work) {
    if (!atomic_get(&stacked)) {
        show_main();
        return;
    }
    if (scene_screen == NULL) {
        scene_screen = status_scenes_blank();
    }
    if (lv_scr_act() != scene_screen) {
        lv_scr_load(scene_screen);
    }
    splash_panel_play(scene_screen, SPLASH_MEET, MEET_HOLD_MS, show_main);
}

static K_WORK_DEFINE(stack_work, stack_show);

static int stack_listener(const zmk_event_t *eh) {
    const struct aun44_stack_state_changed *ev = as_aun44_stack_state_changed(eh);
    if (ev != NULL && zmk_display_is_initialized()) {
        atomic_set(&stacked, ev->stacked);
        k_work_submit_to_queue(zmk_display_work_q(), &stack_work);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(aun44_stack_scene, stack_listener);
ZMK_SUBSCRIPTION(aun44_stack_scene, aun44_stack_state_changed);

bool status_scenes_rest(void) {
    if (!atomic_get(&stacked)) {
        return false;
    }
    if (scene_screen == NULL) {
        scene_screen = status_scenes_blank();
    }
    if (lv_scr_act() != scene_screen) {
        lv_scr_load(scene_screen);
        lv_refr_now(NULL);
    }
    splash_panel_still(SPLASH_REST);
    return true;
}

#else

bool status_scenes_rest(void) { return false; }

#endif

lv_obj_t *status_scenes_sleep(void) {
    lv_obj_t *sleep_screen = status_scenes_blank();

    lv_obj_t *title = lv_label_create(sleep_screen);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_label_set_text(title, "SLEEP");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -8);

    lv_obj_t *hint = lv_label_create(sleep_screen);
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_label_set_text(hint, "press any key");
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, 18);
    return sleep_screen;
}
