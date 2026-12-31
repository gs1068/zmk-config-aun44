/* 起こしたキーが消えないよう、送り先とつながるまで預かる。
 * つながった（相手が知らせを受けると言った）ら、押した順に流す。 */

#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL) || !IS_ENABLED(CONFIG_ZMK_SPLIT)
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#define WAKE_KEYS_HOST 1
#else
#include <zmk/split/bluetooth/uuid.h>
#define WAKE_KEYS_HOST 0
#endif

#include "key_hold.h"

LOG_MODULE_REGISTER(aun44_wake_keys, CONFIG_ZMK_LOG_LEVEL);

#define TICK K_MSEC(50)

static struct key_hold hold;
/* ZMK は出来事をスタックに置いて流す。 指したまま預かると、流すときには壊れている */
static struct zmk_position_state_changed_event held[KEY_HOLD_MAX];

static bool subscribed(struct bt_conn *conn, const struct bt_uuid *uuid) {
    const struct bt_gatt_attr *attr = bt_gatt_find_by_uuid(NULL, 0, uuid);
    return attr != NULL && bt_gatt_is_subscribed(conn, attr, BT_GATT_CCC_NOTIFY);
}

#if WAKE_KEYS_HOST
static bool ready(void) {
    const struct zmk_endpoint_instance ep = zmk_endpoint_get_selected();
    if (ep.transport == ZMK_TRANSPORT_USB) {
        return true;
    }
    if (ep.transport != ZMK_TRANSPORT_BLE) {
        return false;
    }
    struct bt_conn *conn = bt_conn_lookup_addr_le(BT_ID_DEFAULT, zmk_ble_active_profile_addr());
    if (conn == NULL) {
        return false;
    }
    const bool ok = subscribed(conn, BT_UUID_HIDS_REPORT);
    bt_conn_unref(conn);
    return ok;
}
#else
static void find_conn(struct bt_conn *conn, void *data) {
    struct bt_conn_info info;
    struct bt_conn **found = data;
    if (*found == NULL && bt_conn_get_info(conn, &info) == 0 &&
        info.state == BT_CONN_STATE_CONNECTED) {
        *found = bt_conn_ref(conn);
    }
}

static bool ready(void) {
    struct bt_conn *conn = NULL;
    bt_conn_foreach(BT_CONN_TYPE_LE, find_conn, &conn);
    if (conn == NULL) {
        return false;
    }
    const bool ok = subscribed(conn, BT_UUID_DECLARE_128(ZMK_SPLIT_BT_CHAR_POSITION_STATE_UUID));
    bt_conn_unref(conn);
    return ok;
}
#endif

static K_MUTEX_DEFINE(lock);
static uint8_t count;

static void flush(void) {
    for (uint8_t i = 0; i < count; i++) {
        zmk_event_manager_release(&held[i].header);
    }
    LOG_INF("released %u keys held since wake", count);
    count = 0;
}

static void tick(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(tick_work, tick);

static void tick(struct k_work *work) {
    k_mutex_lock(&lock, K_FOREVER);
    if (key_hold_on_tick(&hold, k_uptime_get(), ready())) {
        flush();
    } else if (!hold.over) {
        k_work_schedule(&tick_work, TICK);
    }
    k_mutex_unlock(&lock);
}

static int on_key(const zmk_event_t *eh) {
    int ret = ZMK_EV_EVENT_BUBBLE;

    k_mutex_lock(&lock, K_FOREVER);
    switch (key_hold_on_key(&hold, k_uptime_get(), ready())) {
    case KEY_HOLD_KEEP:
        held[count++] = copy_raised_zmk_position_state_changed(as_zmk_position_state_changed(eh));
        k_work_schedule(&tick_work, TICK);
        ret = ZMK_EV_EVENT_CAPTURED;
        break;
    case KEY_HOLD_FLUSH_THEN_PASS:
        flush();
        break;
    case KEY_HOLD_PASS:
        break;
    }
    k_mutex_unlock(&lock);
    return ret;
}

ZMK_LISTENER(aun44_wake_keys, on_key);
ZMK_SUBSCRIPTION(aun44_wake_keys, zmk_position_state_changed);
