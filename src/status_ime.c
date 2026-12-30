#include <zephyr/kernel.h>

#include <dt-bindings/zmk/hid_usage.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>

#include "panel_window.h"
#include "status_ime.h"
#include "status_parts.h"

static lv_obj_t *eisu;
static lv_obj_t *kana;
static atomic_t ime_in;

void status_ime_create(lv_obj_t *screen, lv_coord_t y) {
    eisu = lv_label_create(screen);
    lv_obj_set_style_text_font(eisu, &lv_font_montserrat_12, LV_PART_MAIN);
    lv_label_set_text(eisu, "A");
    lv_obj_align(eisu, LV_ALIGN_TOP_RIGHT, -PANEL_MARGIN, y);

    kana = lv_label_create(screen);
    lv_obj_set_style_text_font(kana, &status_font_kana, LV_PART_MAIN);
    lv_label_set_text(kana, "あ");
    lv_obj_align(kana, LV_ALIGN_TOP_RIGHT, -PANEL_MARGIN, y);
    status_ime_show(STATUS_IME_UNKNOWN, false);
}

lv_obj_t *status_ime_sign(enum status_ime ime) {
    return ime == STATUS_IME_EISU ? eisu : ime == STATUS_IME_KANA ? kana : NULL;
}

void status_ime_show(enum status_ime ime, bool visible) {
    status_set_visible(eisu, visible && ime == STATUS_IME_EISU);
    status_set_visible(kana, visible && ime == STATUS_IME_KANA);
}

static void ime_show(struct k_work *work) {
    if (eisu != NULL) {
        status_ime_changed(atomic_get(&ime_in));
    }
}

static K_WORK_DEFINE(ime_work, ime_show);

/* キーを打つたびに描き直さない。 英数・かなが変わったときだけ */
static int ime_listener(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    if (ev == NULL || !ev->state || ev->usage_page != HID_USAGE_KEY) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    const enum status_ime ime = ev->keycode == HID_USAGE_KEY_KEYBOARD_LANG1   ? STATUS_IME_KANA
                                : ev->keycode == HID_USAGE_KEY_KEYBOARD_LANG2 ? STATUS_IME_EISU
                                                                              : STATUS_IME_UNKNOWN;
    if (ime != STATUS_IME_UNKNOWN && atomic_set(&ime_in, ime) != ime) {
        k_work_submit_to_queue(zmk_display_work_q(), &ime_work);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(aun44_ime, ime_listener);
ZMK_SUBSCRIPTION(aun44_ime, zmk_keycode_state_changed);
