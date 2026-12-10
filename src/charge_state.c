/* 左は ZMK の USB を持たないので POWER の VBUS 検出を読む。
   CHG が LOW になるのは最初の充電だけ。 満充電のあとの再充電では LOW に戻らない。 */

#define DT_DRV_COMPAT aun44_charge_state

#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>

#include <hal/nrf_power.h>

#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>

#if IS_ENABLED(CONFIG_ZMK_SPLIT) && !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/events/split_peripheral_status_changed.h>
#endif

#include "charge_filter.h"
#include "charge_state.h"
#include "xiao_plus.h"

#define POLL_MS 1000
#define RESEND_AFTER_CONNECT_MS 5000

static const struct device *const charge = DEVICE_DT_GET(DT_DRV_INST(0));
static const struct device *const gpio0 = DEVICE_DT_GET(DT_NODELABEL(gpio0));

static struct charge_filter filter;

static enum aun44_charge read_charge(void) {
    if (!nrf_power_usbregstatus_vbusdet_get(NRF_POWER)) {
        return AUN44_CHARGE_NO_USB;
    }
    return gpio_pin_get_raw(gpio0, XIAO_CHG_PIN) == 0 ? AUN44_CHARGE_CHARGING : AUN44_CHARGE_DONE;
}

static void report(void) {
    input_report_abs(charge, AUN44_CHARGE_CODE, filter.stable, true, K_NO_WAIT);
}

static void poll(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(poll_work, poll);

static void poll(struct k_work *work) {
    if (charge_filter_step(&filter, read_charge())) {
        report();
    }
    k_work_schedule(&poll_work, K_MSEC(POLL_MS));
}

static void resend(struct k_work *work) { report(); }
static K_WORK_DELAYABLE_DEFINE(resend_work, resend);

static int on_event(const zmk_event_t *eh) {
    const struct zmk_activity_state_changed *activity = as_zmk_activity_state_changed(eh);
    if (activity != NULL && activity->state == ZMK_ACTIVITY_SLEEP) {
        k_work_cancel_delayable(&poll_work);
        k_work_cancel_delayable(&resend_work);
    }
#if IS_ENABLED(CONFIG_ZMK_SPLIT) && !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    const struct zmk_split_peripheral_status_changed *split =
        as_zmk_split_peripheral_status_changed(eh);
    if (split != NULL && split->connected) {
        k_work_reschedule(&resend_work, K_MSEC(RESEND_AFTER_CONNECT_MS));
    }
#endif
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(charge_state, on_event);
ZMK_SUBSCRIPTION(charge_state, zmk_activity_state_changed);
#if IS_ENABLED(CONFIG_ZMK_SPLIT) && !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
ZMK_SUBSCRIPTION(charge_state, zmk_split_peripheral_status_changed);
#endif

static int charge_state_init(const struct device *dev) {
    if (!device_is_ready(gpio0)) {
        return -ENODEV;
    }
    gpio_pin_configure(gpio0, XIAO_CHG_PIN, GPIO_INPUT | GPIO_PULL_UP);
    k_work_schedule(&poll_work, K_NO_WAIT);
    return 0;
}

BUILD_ASSERT(DT_NUM_INST_STATUS_OKAY(DT_DRV_COMPAT) == 1, "充電の状態は 1 つだけ");

DEVICE_DT_INST_DEFINE(0, charge_state_init, NULL, NULL, NULL, POST_KERNEL,
                      CONFIG_APPLICATION_INIT_PRIORITY, NULL);
