/* 内蔵のプルアップは付けない。 基板の 1 MΩ が引き上げ、付けると寝ているあいだ約 250 µA 流れる */

#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/retained_mem.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/poweroff.h>
#include <zephyr/sys/reboot.h>

#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/sensor_event.h>
#include <zmk/pm.h>
#include <zmk/usb.h>

#include "charge_input.h"
#include "stack_state_changed.h"
#include "stack_wake.h"

LOG_MODULE_REGISTER(aun44_stack_sleep, CONFIG_ZMK_LOG_LEVEL);

ZMK_EVENT_IMPL(aun44_stack_state_changed);

#define STABLE_MS 1000
/* 起動の直後は USB の有無がまだ決まっていない */
#define BOOT_SETTLE_MS 3000
#define SLEPT_STACKED 0x5a

static const struct gpio_dt_spec sense =
    GPIO_DT_SPEC_GET(DT_COMPAT_GET_ANY_STATUS_OKAY(aun44_stack_sense), gpios);
static const struct device *const memo = DEVICE_DT_GET(DT_NODELABEL(gpregret2));

static struct gpio_callback sense_cb;
static bool touched;
static bool released;

static bool stacked(void) { return gpio_pin_get_dt(&sense) == 1; }

static bool usb_powered(void) {
#if IS_ENABLED(CONFIG_ZMK_USB)
    return zmk_usb_is_powered();
#else
    return false;
#endif
}

static void remember(uint8_t how) { retained_mem_write(memo, 0, &how, sizeof(how)); }

static bool slept_stacked(void) {
    uint8_t how = 0;
    retained_mem_read(memo, 0, &how, sizeof(how));
    remember(0);
    return how == SLEPT_STACKED;
}

static void announce_sleep(void) {
    raise_zmk_activity_state_changed(
        (struct zmk_activity_state_changed){.state = ZMK_ACTIVITY_SLEEP});
}

/* 離したら起きる。 キーでは起きない（鞄の中で押されても寝たまま） */
static void off_until_apart(void) {
    announce_sleep();
    remember(SLEPT_STACKED);
    gpio_pin_interrupt_configure_dt(&sense, GPIO_INT_LEVEL_INACTIVE);
    zmk_pm_soft_off();
    /* 止め損ねると、止めたデバイスは戻らずキーも効かない */
    LOG_ERR("Failed to power off");
    remember(0);
    sys_reboot(SYS_REBOOT_WARM);
}

/* ZMK が時間で寝るときと同じ。 キーで起きる */
static void off_until_key(void) {
    announce_sleep();
    if (zmk_pm_suspend_devices() < 0) {
        LOG_ERR("Failed to suspend all the devices");
        zmk_pm_resume_devices();
        return;
    }
    sys_poweroff();
}

static void sleep_now(struct k_work *work) {
    if (!stack_sleep_due(stacked(), usb_powered())) {
        return;
    }
    LOG_INF("stacked: off until apart");
    off_until_apart();
}

static K_WORK_DELAYABLE_DEFINE(sleep_work, sleep_now);

static void guard(struct k_work *work) {
    if (!stack_guard_due(touched, stacked(), usb_powered())) {
        return;
    }
    LOG_INF("apart but untouched: sleep");
    off_until_key();
}

static K_WORK_DELAYABLE_DEFINE(guard_work, guard);

static void stack_changed(struct k_work *work) {
    bool now = stacked();
    raise_aun44_stack_state_changed(
        (struct aun44_stack_state_changed){.stacked = now && !usb_powered()});
    if (now) {
        k_work_reschedule(&sleep_work, K_MSEC(STABLE_MS));
    } else {
        k_work_cancel_delayable(&sleep_work);
    }
}

static K_WORK_DEFINE(stack_work, stack_changed);

static void on_edge(const struct device *port, struct gpio_callback *cb, gpio_port_pins_t pins) {
    /* 寝る間際に重ね・離しが変わったら、寝てから起こされたのと同じく起き直す。
     * 割り込みを止めて寝ると、離しても起きられない */
    if (stack_edge_reboots(released)) {
        sys_reboot(SYS_REBOOT_WARM);
    }
    k_work_submit(&stack_work);
}

static int on_event(const zmk_event_t *eh) {
    const struct zmk_activity_state_changed *ev = as_zmk_activity_state_changed(eh);
    if (ev == NULL) {
        touched = true;
    } else if (ev->state == ZMK_ACTIVITY_SLEEP) {
        /* 時間で寝たあとに重ねたら、起きて重ねた方の眠りに入り直す。 離したときに起きるため */
        released = true;
        gpio_pin_interrupt_configure_dt(&sense, stack_arm_for_sleep(stacked()) == STACK_ARM_APART
                                                    ? GPIO_INT_LEVEL_INACTIVE
                                                    : GPIO_INT_LEVEL_ACTIVE);
    } else if (released) {
        gpio_pin_interrupt_configure_dt(&sense, GPIO_INT_EDGE_BOTH);
        released = false;
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(aun44_stack_sleep, on_event);
ZMK_SUBSCRIPTION(aun44_stack_sleep, zmk_activity_state_changed);
ZMK_SUBSCRIPTION(aun44_stack_sleep, zmk_position_state_changed);
ZMK_SUBSCRIPTION(aun44_stack_sleep, zmk_sensor_event);

static void on_input(struct input_event *evt, void *user_data) {
    if (!charge_input_is_report(evt)) {
        touched = true;
    }
}

INPUT_CALLBACK_DEFINE(NULL, on_input, NULL);

static int stack_sleep_init(void) {
    if (!gpio_is_ready_dt(&sense) || !device_is_ready(memo)) {
        return -ENODEV;
    }
    gpio_pin_configure_dt(&sense, GPIO_INPUT);
    gpio_init_callback(&sense_cb, on_edge, BIT(sense.pin));
    gpio_add_callback_dt(&sense, &sense_cb);
    gpio_pin_interrupt_configure_dt(&sense, GPIO_INT_EDGE_BOTH);
    k_work_schedule(&sleep_work, K_MSEC(BOOT_SETTLE_MS));
    if (slept_stacked()) {
        k_work_schedule(&guard_work, K_MSEC(STACK_APART_GUARD_MS));
    }
    return 0;
}

SYS_INIT(stack_sleep_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
