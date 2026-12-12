#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>

#include <zmk/battery.h>
#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>

#include "charge_state.h"
#if IS_ENABLED(CONFIG_AUN44_STACK_SLEEP)
#include "stack_state_changed.h"
#endif
#include "status_led.h"
#include "xiao_plus.h"

/* ZMK は起動するとすぐ電池を 1 回読む（`battery.c` の K_NO_WAIT）。 読み終えてから出す */
#define BOOT_DELAY_MS 1000
#define BOOT_SHOW_MS 500
#define KEY_SHOW_MS 1000

#define LOW_PCT 10
#define LOW_EVERY_MS 30000
#define LOW_BLINK_MS 100

/* 重ねてから寝るまで（`stack_sleep.c` の 1 秒）に点滅を終える。
 * 磁石が寄る間のばたつきは待ってから光る */
#define STACK_SETTLE_MS 200
#define STACK_BLINK_MS 100
#define STACK_BLINKS 2

#define HIGH_PCT 50
#define MID_PCT 20

static const struct gpio_dt_spec red = GPIO_DT_SPEC_GET(XIAO_LED_RED, gpios);
static const struct gpio_dt_spec green = GPIO_DT_SPEC_GET(XIAO_LED_GREEN, gpios);
static const struct gpio_dt_spec blue = GPIO_DT_SPEC_GET(XIAO_LED_BLUE, gpios);
static const struct device *const charge =
    DEVICE_DT_GET(DT_COMPAT_GET_ANY_STATUS_OKAY(aun44_charge_state));

enum color { COLOR_OFF, COLOR_RED, COLOR_GREEN, COLOR_YELLOW, COLOR_BLUE };

static enum color steady = COLOR_OFF;
static enum color flash_color = COLOR_OFF;
static bool flashing;

static void paint(enum color c) {
    gpio_pin_set_dt(&red, c == COLOR_RED || c == COLOR_YELLOW);
    gpio_pin_set_dt(&green, c == COLOR_GREEN || c == COLOR_YELLOW);
    gpio_pin_set_dt(&blue, c == COLOR_BLUE);
}

static void render(void) { paint(flashing ? flash_color : steady); }

static void flash_end(struct k_work *work) {
    flashing = false;
    render();
}
static K_WORK_DELAYABLE_DEFINE(flash_end_work, flash_end);

static void flash(enum color c, int ms) {
    flash_color = c;
    flashing = true;
    render();
    k_work_reschedule(&flash_end_work, K_MSEC(ms));
}

static enum color level_color(uint8_t pct) {
    if (pct >= HIGH_PCT) {
        return COLOR_GREEN;
    }
    return pct >= MID_PCT ? COLOR_YELLOW : COLOR_RED;
}

static void show_level(int ms) { flash(level_color(zmk_battery_state_of_charge()), ms); }

static void boot_show(struct k_work *work) { show_level(BOOT_SHOW_MS); }
static K_WORK_DELAYABLE_DEFINE(boot_work, boot_show);

static void key_show(struct k_work *work) { show_level(KEY_SHOW_MS); }
static K_WORK_DEFINE(show_work, key_show);

void aun44_status_led_show_battery(void) { k_work_submit(&show_work); }

static void low_check(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(low_work, low_check);

static void low_check(struct k_work *work) {
    if (steady == COLOR_OFF && zmk_battery_state_of_charge() < LOW_PCT) {
        flash(COLOR_RED, LOW_BLINK_MS);
    }
    k_work_schedule(&low_work, K_MSEC(LOW_EVERY_MS));
}

static const enum color charge_color[] = {
    [AUN44_CHARGE_NO_USB] = COLOR_OFF,
    [AUN44_CHARGE_CHARGING] = COLOR_RED,
    [AUN44_CHARGE_DONE] = COLOR_GREEN,
};

static atomic_t charge_now = ATOMIC_INIT(AUN44_CHARGE_NO_USB);

static void charge_show(struct k_work *work) {
    steady = charge_color[atomic_get(&charge_now)];
    render();
}
static K_WORK_DEFINE(charge_work, charge_show);

static void on_charge(struct input_event *evt, void *user_data) {
    if (evt->type != INPUT_EV_ABS || evt->code != AUN44_CHARGE_CODE ||
        evt->value >= ARRAY_SIZE(charge_color)) {
        return;
    }
    atomic_set(&charge_now, evt->value);
    k_work_submit(&charge_work);
}

INPUT_CALLBACK_DEFINE(charge, on_charge, NULL);

#if IS_ENABLED(CONFIG_AUN44_STACK_SLEEP)
static int stack_steps;

static void stack_blink(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(stack_work, stack_blink);

static void stack_blink(struct k_work *work) {
    flashing = stack_steps % 2 == 0;
    flash_color = COLOR_BLUE;
    render();
    if (++stack_steps < STACK_BLINKS * 2) {
        k_work_schedule(&stack_work, K_MSEC(STACK_BLINK_MS));
    }
}

static int on_stack(const zmk_event_t *eh) {
    const struct aun44_stack_state_changed *ev = as_aun44_stack_state_changed(eh);
    if (ev == NULL) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    k_work_cancel_delayable(&flash_end_work);
    if (ev->stacked) {
        stack_steps = 0;
        k_work_reschedule(&stack_work, K_MSEC(STACK_SETTLE_MS));
    } else {
        k_work_cancel_delayable(&stack_work);
        flashing = false;
        render();
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(status_led_stack, on_stack);
ZMK_SUBSCRIPTION(status_led_stack, aun44_stack_state_changed);
#endif

/* ディープスリープでは GPIO の出力が残るので、寝る前に消す */
static int on_activity(const zmk_event_t *eh) {
    const struct zmk_activity_state_changed *ev = as_zmk_activity_state_changed(eh);
    if (ev && ev->state == ZMK_ACTIVITY_SLEEP) {
        k_work_cancel_delayable(&low_work);
        k_work_cancel_delayable(&boot_work);
        k_work_cancel_delayable(&flash_end_work);
#if IS_ENABLED(CONFIG_AUN44_STACK_SLEEP)
        k_work_cancel_delayable(&stack_work);
#endif
        paint(COLOR_OFF);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(status_led, on_activity);
ZMK_SUBSCRIPTION(status_led, zmk_activity_state_changed);

static int status_led_init(void) {
    if (!gpio_is_ready_dt(&red) || !gpio_is_ready_dt(&green) || !gpio_is_ready_dt(&blue)) {
        return -ENODEV;
    }
    gpio_pin_configure_dt(&red, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&green, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure_dt(&blue, GPIO_OUTPUT_INACTIVE);
    k_work_schedule(&boot_work, K_MSEC(BOOT_DELAY_MS));
    k_work_schedule(&low_work, K_MSEC(LOW_EVERY_MS));
    return 0;
}

SYS_INIT(status_led_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
