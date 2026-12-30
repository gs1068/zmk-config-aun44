#include <ctype.h>

#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <lvgl.h>

#include <dt-bindings/zmk/hid_usage.h>
#include <zmk/activity.h>
#include <zmk/battery.h>
#include <zmk/ble.h>
#include <zmk/display.h>
#include <zmk/endpoints.h>
#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/hid_indicators_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/hid_indicators.h>
#include <zmk/keymap.h>
#include <zmk/split/central.h>

#if IS_ENABLED(CONFIG_AUN44_BALL)
#include "ball_state_changed.h"
#endif
#include "charge_state.h"
#include "check_screen.h"
#include "panel_flip.h"
#include "panel_window.h"
#include "splash_font.h"
#if IS_ENABLED(CONFIG_AUN44_AGENT_NOTICE)
#include "status_agent.h"
#endif
#include "status_ime.h"
#include "status_parts.h"
#include "status_tune.h"
#include "status_colors.h"
#include "status_scenes.h"

LOG_MODULE_REGISTER(aun44_status, CONFIG_ZMK_LOG_LEVEL);

/* 寝る前の絵を描き終えるまで待つ。表示の仕事が同じキューだと自分を待って止まる。 */
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_DISPLAY_WORK_QUEUE_DEDICATED),
             "aun44 の画面は専用の表示キューが要る");

#define STATUS_NODE DT_COMPAT_GET_ANY_STATUS_OKAY(aun44_status_screen)
#define MOUSE_LAYER DT_PROP(STATUS_NODE, mouse_layer)
#define SCROLL_LAYER DT_PROP(STATUS_NODE, scroll_layer)
#define GESTURE_LAYER DT_PROP_OR(STATUS_NODE, gesture_layer, -1)
#define TUNE_LAYER DT_PROP_OR(STATUS_NODE, tune_layer, -1)

#define LEFT_SOURCE 0

#define UNKNOWN_LEVEL 0
#define FULL_LEVEL 100

#define LAYER_X PANEL_MARGIN
#define LAYER_Y 4
#define MARK_Y (BALL_Y - 1)
#define MARK_GAP 4
#define BALL_X LAYER_X
#define BALL_Y 27
#define DIVIDER_Y 43
#define BATTERY_Y 46
#define HALF_PITCH 77
#define SIDE_NAME_X 0
#define SEGMENT_X 10
#define SEGMENT_COUNT 10
#define SEGMENT_WIDTH 2
#define SEGMENT_GAP 1
#define SEGMENT_HEIGHT 10
#define SEGMENT_EMPTY_LINE 2
#define LEVEL_X 41
#define LEVEL_WIDTH 24
#define BADGE_PAD 2
#define LAYER_NAME_MAX 16
#define CONN_TEXT_MAX 16

enum side { SIDE_LEFT, SIDE_RIGHT, SIDE_COUNT };
enum ball_mode { BALL_POINT, BALL_SCROLL };

static const char *const SIDE_NAME[SIDE_COUNT] = {"L", "R"};
static const char *const BALL_NAME[] = {"POINT", "SCROLL"};
static const char *const IME_NAME[] = {"", " EISU", " KANA"};

/* ログの形は tests/ble/ が照合する */
static struct {
    char layer[LAYER_NAME_MAX];
    enum ball_mode ball;
    char conn[CONN_TEXT_MAX];
    bool caps;
    enum status_ime ime;
    bool tuning;
    uint8_t level[SIDE_COUNT];
    enum aun44_charge charge[SIDE_COUNT];
} shown;

static lv_obj_t *main_screen;
static lv_obj_t *sleep_screen;
static lv_obj_t *layer_label;
static lv_obj_t *conn_label;
static lv_obj_t *caps_badge;
static lv_obj_t *mark_label;
static lv_obj_t *ball_label;
static lv_obj_t *side_labels[SIDE_COUNT];
static lv_obj_t *level_labels[SIDE_COUNT];
static lv_obj_t *segments[SIDE_COUNT][SEGMENT_COUNT];

/* 区画ごとに見た目を持たせると LVGL のメモリが尽きて落ちる。 共有する */
static lv_style_t segment_style;
static lv_style_t segment_filled_style;

static void log_shown(void) {
    LOG_DBG("screen: %s %s %s%s%s%s L=%u%s R=%u%s", shown.layer, BALL_NAME[shown.ball], shown.conn,
            shown.caps ? " CAPS" : "", IME_NAME[shown.ime], shown.tuning ? " TUNE" : "",
            shown.level[SIDE_LEFT], shown.charge[SIDE_LEFT] == AUN44_CHARGE_CHARGING ? "+" : "",
            shown.level[SIDE_RIGHT], shown.charge[SIDE_RIGHT] == AUN44_CHARGE_CHARGING ? "+" : "");
}

static void show_side(enum side side) {
    lv_label_set_text(side_labels[side], shown.charge[side] == AUN44_CHARGE_CHARGING
                                             ? LV_SYMBOL_CHARGE
                                             : SIDE_NAME[side]);
}

static atomic_t charge_in[SIDE_COUNT];

static void charge_show(struct k_work *work) {
    /* 充電の入力は画面を作る前にも届く。 作ったときにもう一度積む（zmk_display_status_screen） */
    if (side_labels[SIDE_LEFT] == NULL) {
        return;
    }
    for (int side = 0; side < SIDE_COUNT; side++) {
        shown.charge[side] = atomic_get(&charge_in[side]);
        show_side(side);
    }
    log_shown();
}

static K_WORK_DEFINE(charge_work, charge_show);

static void charge_report(enum side side, struct input_event *evt) {
    if (evt->type != INPUT_EV_ABS || evt->code != AUN44_CHARGE_CODE) {
        return;
    }
    atomic_set(&charge_in[side], evt->value);
    k_work_submit_to_queue(zmk_display_work_q(), &charge_work);
}

#if DT_NODE_HAS_PROP(STATUS_NODE, right_charge)
static void on_right_charge(struct input_event *evt, void *user_data) {
    charge_report(SIDE_RIGHT, evt);
}
INPUT_CALLBACK_DEFINE(DEVICE_DT_GET(DT_PHANDLE(STATUS_NODE, right_charge)), on_right_charge, NULL);
#endif

#if DT_NODE_HAS_PROP(STATUS_NODE, left_charge)
static void on_left_charge(struct input_event *evt, void *user_data) {
    charge_report(SIDE_LEFT, evt);
}
INPUT_CALLBACK_DEFINE(DEVICE_DT_GET(DT_PHANDLE(STATUS_NODE, left_charge)), on_left_charge, NULL);
#endif

struct batteries {
    uint8_t level[SIDE_COUNT];
};

static void batteries_update(struct batteries batteries) {
    for (int side = 0; side < SIDE_COUNT; side++) {
        uint8_t level = batteries.level[side];
        /* 0 は「分からない」。 切れたときも ZMK は 0 を流す */
        int filled = DIV_ROUND_UP(level * SEGMENT_COUNT, FULL_LEVEL);

        if (level == UNKNOWN_LEVEL) {
            lv_label_set_text(level_labels[side], "--");
            atomic_set(&charge_in[side], AUN44_CHARGE_NO_USB);
            shown.charge[side] = AUN44_CHARGE_NO_USB;
            show_side(side);
        } else {
            lv_label_set_text_fmt(level_labels[side], "%u", level);
        }
        for (int i = 0; i < SEGMENT_COUNT; i++) {
            lv_obj_remove_style(segments[side][i], &segment_filled_style, LV_PART_MAIN);
            if (i < filled) {
                lv_obj_add_style(segments[side][i], &segment_filled_style, LV_PART_MAIN);
            }
        }
        shown.level[side] = level;
    }
    log_shown();
}

static struct batteries batteries_get(const zmk_event_t *eh) {
    struct batteries batteries = {.level = {[SIDE_RIGHT] = zmk_battery_state_of_charge()}};
    zmk_split_central_get_peripheral_battery_level(LEFT_SOURCE, &batteries.level[SIDE_LEFT]);
    return batteries;
}

ZMK_DISPLAY_WIDGET_LISTENER(aun44_batteries, struct batteries, batteries_update, batteries_get)
ZMK_SUBSCRIPTION(aun44_batteries, zmk_battery_state_changed);
ZMK_SUBSCRIPTION(aun44_batteries, zmk_peripheral_battery_state_changed);

struct layers {
    zmk_keymap_layer_id_t key_layer;
    enum ball_mode ball;
    bool tuning;
};

static bool is_ball_layer(zmk_keymap_layer_id_t id) {
    return id == MOUSE_LAYER || id == SCROLL_LAYER || id == GESTURE_LAYER || id == TUNE_LAYER;
}

static struct layers layers_get(const zmk_event_t *eh) {
    struct layers layers = {
        .key_layer = zmk_keymap_layer_default(),
        .ball = BALL_POINT,
        .tuning = TUNE_LAYER >= 0 && zmk_keymap_layer_active(TUNE_LAYER),
    };
    bool key_found = false;
    bool ball_found = false;

    for (int index = ZMK_KEYMAP_LAYERS_LEN - 1; index >= 0; index--) {
        zmk_keymap_layer_id_t id = zmk_keymap_layer_index_to_id(index);
        if (id == ZMK_KEYMAP_LAYER_ID_INVAL || !zmk_keymap_layer_active(id)) {
            continue;
        }
        if (!ball_found && id == SCROLL_LAYER) {
            layers.ball = BALL_SCROLL;
            ball_found = true;
        }
        if (!key_found && !is_ball_layer(id)) {
            layers.key_layer = id;
            key_found = true;
        }
    }
    return layers;
}

static void layers_update(struct layers layers) {
    const char *name = zmk_keymap_layer_name(layers.key_layer);

    if (name == NULL || name[0] == '\0') {
        snprintf(shown.layer, sizeof(shown.layer), "%u", layers.key_layer);
    } else {
        size_t i = 0;
        for (; name[i] != '\0' && i + 1 < sizeof(shown.layer); i++) {
            shown.layer[i] = toupper((unsigned char)name[i]);
        }
        shown.layer[i] = '\0';
    }
    shown.ball = layers.ball;
    shown.tuning = layers.tuning;
    lv_label_set_text(layer_label, shown.layer);
    lv_label_set_text(ball_label, BALL_NAME[shown.ball]);
    status_tune_show(shown.tuning);
    log_shown();
}

ZMK_DISPLAY_WIDGET_LISTENER(aun44_layers, struct layers, layers_update, layers_get)
ZMK_SUBSCRIPTION(aun44_layers, zmk_layer_state_changed);

struct output {
    struct zmk_endpoint_instance endpoint;
    bool connected;
    bool bonded;
};

static struct output output_get(const zmk_event_t *eh) {
    return (struct output){
        .endpoint = zmk_endpoint_get_selected(),
        .connected = zmk_ble_active_profile_is_connected(),
        .bonded = !zmk_ble_active_profile_is_open(),
    };
}

/* 右端の札は 1 つ。 Caps Lock が入っている間だけ CAPS、ふだんは英数／かな */
static lv_obj_t *right_sign(void) { return shown.caps ? caps_badge : status_ime_sign(shown.ime); }

static void place_mark(void) {
    lv_obj_t *sign = right_sign();
    if (sign == NULL) {
        lv_obj_align(mark_label, LV_ALIGN_TOP_RIGHT, -PANEL_MARGIN, MARK_Y);
    } else {
        lv_obj_update_layout(sign);
        lv_obj_align_to(mark_label, sign, LV_ALIGN_OUT_LEFT_MID, -MARK_GAP, 0);
    }
}

static void show_right_sign(void) {
    status_set_visible(caps_badge, shown.caps);
    status_ime_show(shown.ime, !shown.caps);
    place_mark();
}

static void output_update(struct output output) {
    const char *mark = "";
    if (output.endpoint.transport == ZMK_TRANSPORT_USB) {
        lv_label_set_text(conn_label, "USB");
        snprintf(shown.conn, sizeof(shown.conn), "USB");
    } else {
        int number = output.endpoint.ble.profile_index + 1;
        const char *state = output.connected ? "connected" : output.bonded ? "lost" : "open";
        mark = output.connected ? "" : output.bonded ? LV_SYMBOL_CLOSE : "?";

        lv_label_set_text_fmt(conn_label, "BT%d", number);
        snprintf(shown.conn, sizeof(shown.conn), "BT%d:%s", number, state);
    }
    lv_label_set_text(mark_label, mark);
    place_mark();
    log_shown();
}

ZMK_DISPLAY_WIDGET_LISTENER(aun44_output, struct output, output_update, output_get)
ZMK_SUBSCRIPTION(aun44_output, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(aun44_output, zmk_ble_active_profile_changed);

/* HID の LED のレポートは使用番号 n をビット n-1 に載せる。 */
#define CAPS_LOCK_BIT BIT(HID_USAGE_LED_CAPS_LOCK - 1)

struct caps {
    bool on;
};

static struct caps caps_get(const zmk_event_t *eh) {
    return (struct caps){.on = (zmk_hid_indicators_get_current_profile() & CAPS_LOCK_BIT) != 0};
}

static void caps_update(struct caps caps) {
    shown.caps = caps.on;
    show_right_sign();
    log_shown();
}

ZMK_DISPLAY_WIDGET_LISTENER(aun44_caps, struct caps, caps_update, caps_get)
ZMK_SUBSCRIPTION(aun44_caps, zmk_hid_indicators_changed);

void status_ime_changed(enum status_ime ime) {
    shown.ime = ime;
    show_right_sign();
    log_shown();
}

#if IS_ENABLED(CONFIG_AUN44_BALL)
static struct aun44_ball_state_changed ball_get(const zmk_event_t *eh) {
    return aun44_ball_state();
}

static void ball_update(struct aun44_ball_state_changed ball) {
    status_tune_set(ball.pct_x, ball.pct_y);
}

ZMK_DISPLAY_WIDGET_LISTENER(aun44_ball, struct aun44_ball_state_changed, ball_update, ball_get)
ZMK_SUBSCRIPTION(aun44_ball, aun44_ball_state_changed);
#endif

static void show_sleep(struct k_work *work) {
    if (status_scenes_rest()) {
        LOG_DBG("screen: stacked sleep");
        return;
    }
    lv_scr_load(sleep_screen);
    lv_refr_now(NULL);
    LOG_DBG("screen: sleep");
}

static K_WORK_DEFINE(sleep_work, show_sleep);

static int sleep_listener(const zmk_event_t *eh) {
    const struct zmk_activity_state_changed *ev = as_zmk_activity_state_changed(eh);

    if (ev != NULL && ev->state == ZMK_ACTIVITY_SLEEP && zmk_display_is_initialized()) {
        struct k_work_sync sync;
        /* この後すぐ電源が落ちる。 描き終わるまで返さない */
        k_work_submit_to_queue(zmk_display_work_q(), &sleep_work);
        k_work_flush(&sleep_work, &sync);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(aun44_sleep, sleep_listener);
ZMK_SUBSCRIPTION(aun44_sleep, zmk_activity_state_changed);

static void create_battery(lv_obj_t *screen, enum side side) {
    lv_coord_t x0 = PANEL_MARGIN + side * HALF_PITCH;
    side_labels[side] = status_label(screen, &lv_font_montserrat_12, x0 + SIDE_NAME_X, BATTERY_Y);
    show_side(side);

    for (int i = 0; i < SEGMENT_COUNT; i++) {
        lv_obj_t *segment = lv_obj_create(screen);
        lv_obj_remove_style_all(segment);
        lv_obj_add_style(segment, &segment_style, LV_PART_MAIN);
        lv_obj_set_pos(segment, x0 + SEGMENT_X + i * (SEGMENT_WIDTH + SEGMENT_GAP), BATTERY_Y + 2);
        segments[side][i] = segment;
    }

    level_labels[side] = status_label(screen, &lv_font_montserrat_12, x0 + LEVEL_X, BATTERY_Y);
    lv_obj_set_width(level_labels[side], LEVEL_WIDTH);
    lv_obj_set_style_text_align(level_labels[side], LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
}

static void create_styles(void) {
    lv_style_init(&segment_style);
    lv_style_set_width(&segment_style, SEGMENT_WIDTH);
    lv_style_set_height(&segment_style, SEGMENT_HEIGHT);
    lv_style_set_border_color(&segment_style, PANEL_BLACK);
    lv_style_set_border_width(&segment_style, SEGMENT_EMPTY_LINE);
    lv_style_set_border_side(&segment_style, LV_BORDER_SIDE_BOTTOM);

    lv_style_init(&segment_filled_style);
    lv_style_set_bg_color(&segment_filled_style, PANEL_BLACK);
    lv_style_set_bg_opa(&segment_filled_style, LV_OPA_COVER);
}

static void create_main(void) {
    main_screen = status_scenes_blank();

    layer_label = status_label(main_screen, &lv_font_montserrat_24, LAYER_X, LAYER_Y);
    conn_label = lv_label_create(main_screen);
    lv_obj_set_style_text_font(conn_label, &lv_font_montserrat_24, LV_PART_MAIN);
    lv_obj_align(conn_label, LV_ALIGN_TOP_RIGHT, -PANEL_MARGIN, LAYER_Y);

    caps_badge = lv_label_create(main_screen);
    lv_label_set_text(caps_badge, "CAPS");
    lv_obj_set_style_text_font(caps_badge, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(caps_badge, PANEL_WHITE, LV_PART_MAIN);
    lv_obj_set_style_bg_color(caps_badge, PANEL_BLACK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(caps_badge, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(caps_badge, BADGE_PAD, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(caps_badge, 1, LV_PART_MAIN);
    lv_obj_align(caps_badge, LV_ALIGN_TOP_RIGHT, -PANEL_MARGIN, BALL_Y + 1);
    lv_obj_add_flag(caps_badge, LV_OBJ_FLAG_HIDDEN);

    mark_label = lv_label_create(main_screen);
    lv_obj_set_style_text_font(mark_label, &lv_font_montserrat_14, LV_PART_MAIN);
    lv_label_set_text(mark_label, "");

    status_ball_mark(main_screen, BALL_X, BALL_Y + 3);
    ball_label = status_label(main_screen, &lv_font_montserrat_12,
                              BALL_X + STATUS_BALL_SIZE + STATUS_BALL_GAP, BALL_Y);
    lv_obj_set_style_bg_color(ball_label, PANEL_BLACK, LV_PART_MAIN);

    status_box(main_screen, PANEL_MARGIN, DIVIDER_Y, LV_HOR_RES - 2 * PANEL_MARGIN, 1);

    for (int side = 0; side < SIDE_COUNT; side++) {
        create_battery(main_screen, side);
    }
    status_ime_create(main_screen, BALL_Y);
#if IS_ENABLED(CONFIG_AUN44_AGENT_NOTICE)
    status_agent_create(main_screen, DIVIDER_Y);
#endif
    status_tune_create(main_screen);
}

lv_obj_t *zmk_display_status_screen(void) {
    panel_flip_install(lv_display_get_default());
    create_styles();
    create_main();
    sleep_screen = status_scenes_sleep();

    aun44_layers_init();
    aun44_output_init();
    aun44_caps_init();
    aun44_batteries_init();
#if IS_ENABLED(CONFIG_AUN44_BALL)
    aun44_ball_init();
#endif
    k_work_submit_to_queue(zmk_display_work_q(), &charge_work);

#if IS_ENABLED(CONFIG_AUN44_CHECK)
    /* 部品は作っておく。 作らないと、レイヤーや電池の知らせが無い部品を書き換えて落ちる */
    return check_screen_start();
#endif
    return status_scenes_start(main_screen);
}
