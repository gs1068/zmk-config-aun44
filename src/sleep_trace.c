#include <hal/nrf_power.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <zmk/activity.h>
#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/sensor_event.h>

LOG_MODULE_REGISTER(aun44_sleep_trace, LOG_LEVEL_INF);

#define DUMP_S 5
#define SAMPLE_MS 100
#define DEVICES 8
#define BLINKS 16
#define MS_PER_S 1000

static struct {
    const struct device *dev;
    uint32_t count;
    uint32_t total;
    int64_t last_ms;
    int32_t value;
} devices[DEVICES];

static void on_input(struct input_event *evt, void *user_data) {
    for (int i = 0; i < DEVICES; i++) {
        if (devices[i].dev == evt->dev || devices[i].dev == NULL) {
            devices[i].dev = evt->dev;
            devices[i].count++;
            devices[i].total++;
            devices[i].last_ms = k_uptime_get();
            devices[i].value = evt->value;
            return;
        }
    }
}

INPUT_CALLBACK_DEFINE(NULL, on_input, NULL);

static int64_t last_key_ms;
static int64_t last_sensor_ms;

static int on_event(const zmk_event_t *eh) {
    if (as_zmk_position_state_changed(eh) != NULL) {
        last_key_ms = k_uptime_get();
    } else if (as_zmk_sensor_event(eh) != NULL) {
        last_sensor_ms = k_uptime_get();
    } else if (as_zmk_activity_state_changed(eh) != NULL) {
        LOG_INF("activity -> %d at=%lld", as_zmk_activity_state_changed(eh)->state,
                k_uptime_get() / MS_PER_S);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(aun44_sleep_trace, on_event);
ZMK_SUBSCRIPTION(aun44_sleep_trace, zmk_position_state_changed);
ZMK_SUBSCRIPTION(aun44_sleep_trace, zmk_sensor_event);
ZMK_SUBSCRIPTION(aun44_sleep_trace, zmk_activity_state_changed);

static struct {
    int64_t at_ms;
    int32_t len_ms;
} blinks[BLINKS];
static uint32_t blink_n;
static int64_t vbus_since;
static bool vbus_was;

static void sample(struct k_timer *t) {
    bool now = nrf_power_usbregstatus_vbusdet_get(NRF_POWER);
    int64_t ms = k_uptime_get();
    if (now && !vbus_was) {
        vbus_since = ms;
    } else if (!now && vbus_was) {
        blinks[blink_n % BLINKS].at_ms = vbus_since;
        blinks[blink_n % BLINKS].len_ms = ms - vbus_since;
        blink_n++;
    }
    vbus_was = now;
}

K_TIMER_DEFINE(sample_timer, sample, NULL);

static void param_updated(struct bt_conn *conn, uint16_t interval, uint16_t latency,
                          uint16_t timeout) {
    struct bt_conn_info info;
    bt_conn_get_info(conn, &info);
    LOG_INF("conn role=%d interval=%u latency=%u timeout=%u at=%lld", info.role, interval, latency,
            timeout, k_uptime_get() / MS_PER_S);
}

static void disconnected(struct bt_conn *conn, uint8_t reason) {
    LOG_INF("disconnected reason=0x%02x at=%lld", reason, k_uptime_get() / MS_PER_S);
}

BT_CONN_CB_DEFINE(aun44_sleep_trace_conn) = {
    .le_param_updated = param_updated,
    .disconnected = disconnected,
};

static void dump(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(dump_work, dump);

static void dump(struct k_work *work) {
    LOG_INF("t=%lld state=%d key_at=%lld sensor_at=%lld", k_uptime_get() / MS_PER_S,
            zmk_activity_get_state(), last_key_ms / MS_PER_S, last_sensor_ms / MS_PER_S);
    for (int i = 0; i < DEVICES && devices[i].dev != NULL; i++) {
        LOG_INF("  %s count=%u total=%u at=%lld value=%d", devices[i].dev->name, devices[i].count,
                devices[i].total, devices[i].last_ms / MS_PER_S, devices[i].value);
        devices[i].count = 0;
    }
    for (uint32_t i = blink_n > BLINKS ? blink_n - BLINKS : 0; i < blink_n; i++) {
        LOG_INF("  vbus #%u at=%lld len=%d ms", i, blinks[i % BLINKS].at_ms / MS_PER_S,
                blinks[i % BLINKS].len_ms);
    }
    k_work_schedule(&dump_work, K_SECONDS(DUMP_S));
}

static int sleep_trace_init(void) {
    uint32_t cause = 0;
    hwinfo_get_reset_cause(&cause);
    LOG_INF("reset cause 0x%08x (low power wake %d)", cause, (cause & RESET_LOW_POWER_WAKE) != 0);
    k_work_schedule(&dump_work, K_SECONDS(DUMP_S));
    k_timer_start(&sample_timer, K_MSEC(SAMPLE_MS), K_MSEC(SAMPLE_MS));
    return 0;
}

SYS_INIT(sleep_trace_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
