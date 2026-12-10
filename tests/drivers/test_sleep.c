#define DT_DRV_COMPAT aun44_test_sleep

#include <zephyr/device.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>

#include <zmk/activity.h>
#include <zmk/events/activity_state_changed.h>

static void announce_sleep(struct k_work *work) {
    raise_zmk_activity_state_changed(
        (struct zmk_activity_state_changed){.state = ZMK_ACTIVITY_SLEEP});
}

static K_WORK_DELAYABLE_DEFINE(sleep_work, announce_sleep);

static int test_sleep_init(void) {
    k_work_schedule(&sleep_work, K_MSEC(DT_INST_PROP(0, at_ms)));
    return 0;
}

SYS_INIT(test_sleep_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
