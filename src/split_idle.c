#include <zephyr/bluetooth/conn.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/sensor_event.h>
#include <zmk/usb.h>

#include "charge_input.h"
#include "split_ladder.h"

LOG_MODULE_REGISTER(aun44_split_idle, CONFIG_ZMK_LOG_LEVEL);

#define BASE_INTERVAL CONFIG_ZMK_SPLIT_BLE_PREF_INT
#define BASE_LATENCY CONFIG_ZMK_SPLIT_BLE_PREF_LATENCY
#define TIMEOUT CONFIG_ZMK_SPLIT_BLE_PREF_TIMEOUT
#define RETRY_MS 500

/* 間隔の単位は 1.25 ms、監視の時間の単位は 10 ms（Bluetooth Core Vol 6 Part B §4.5.2） */
#define INTERVAL_UNIT_US 1250
#define TIMEOUT_UNIT_US 10000

#define LONGEST SPLIT_LADDER_LONGEST

/* 監視の時間は、相手が黙ってよい時間（(1 + 飛ばせる回数) × 間隔）の 2 倍より長くなければならない */
BUILD_ASSERT(2 * (1 + BASE_LATENCY / LONGEST) * LONGEST * BASE_INTERVAL * INTERVAL_UNIT_US <
                 TIMEOUT * TIMEOUT_UNIT_US,
             "いちばん伸ばした段が監視の時間に収まらない");

static int64_t last_touch_ms;
static int wanted;
static int applied;
/* 繋がったことは BT の受信のスレッドで知る。 applied は update の中だけで書く */
static atomic_t reconnected;

static void apply_to_split(struct bt_conn *conn, void *data) {
    int *err = data;
    struct bt_conn_info info;
    if (bt_conn_get_info(conn, &info) < 0 || info.role != BT_CONN_ROLE_CENTRAL ||
        info.state != BT_CONN_STATE_CONNECTED) {
        return;
    }
    struct split_stage s = split_ladder_at(wanted, BASE_INTERVAL, BASE_LATENCY);
    int rc =
        bt_conn_le_param_update(conn, BT_LE_CONN_PARAM(s.interval, s.interval, s.latency, TIMEOUT));
    if (rc < 0 && rc != -EALREADY) {
        *err = rc;
    }
}

static bool usb_powered(void) {
#if IS_ENABLED(CONFIG_ZMK_USB) && !IS_ENABLED(CONFIG_AUN44_SPLIT_IDLE_ON_USB)
    return zmk_usb_is_powered();
#else
    return false;
#endif
}

static void update(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(update_work, update);

static void update(struct k_work *work) {
    if (atomic_clear(&reconnected)) {
        applied = 0;
    }
    int64_t idle_ms = k_uptime_get() - last_touch_ms;
    wanted = usb_powered() ? 0 : split_ladder_pick(idle_ms);

    if (wanted != applied) {
        int err = 0;
        bt_conn_foreach(BT_CONN_TYPE_LE, apply_to_split, &err);
        if (err < 0) {
            LOG_DBG("split idle: stage %d failed (%d), retry", wanted, err);
            k_work_reschedule(&update_work, K_MSEC(RETRY_MS));
            return;
        }
        LOG_DBG("split idle: stage %d", wanted);
        applied = wanted;
    }

    if (wanted + 1 < SPLIT_LADDER_STAGES) {
        k_work_reschedule(&update_work,
                          K_MSEC(MAX(split_ladder_starts_ms(wanted + 1) - idle_ms, RETRY_MS)));
    }
}

static void touched(void) {
    last_touch_ms = k_uptime_get();
    k_work_reschedule(&update_work, K_NO_WAIT);
}

static int on_event(const zmk_event_t *eh) {
    touched();
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(aun44_split_idle, on_event);
ZMK_SUBSCRIPTION(aun44_split_idle, zmk_position_state_changed);
ZMK_SUBSCRIPTION(aun44_split_idle, zmk_sensor_event);

static void on_input(struct input_event *evt, void *user_data) {
    if (!charge_input_is_report(evt)) {
        touched();
    }
}

INPUT_CALLBACK_DEFINE(NULL, on_input, NULL);

/* 繋がった直後は ZMK が ZMK_SPLIT_BLE_PREF_INT で結ぶ */
static void connected(struct bt_conn *conn, uint8_t err) {
    struct bt_conn_info info;
    if (err != 0 || bt_conn_get_info(conn, &info) < 0 || info.role != BT_CONN_ROLE_CENTRAL) {
        return;
    }
    atomic_set(&reconnected, 1);
    k_work_reschedule(&update_work, K_NO_WAIT);
}

BT_CONN_CB_DEFINE(aun44_split_idle_conn) = {
    .connected = connected,
};
