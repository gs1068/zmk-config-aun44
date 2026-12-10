/* 接点が閉じたまま寝ると、内蔵のプルアップ 1 本につき約 250 µA 流れ続ける。 */

#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>

#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>

#define ENCODER DT_NODELABEL(left_encoder)

static const struct gpio_dt_spec pins[] = {
    GPIO_DT_SPEC_GET(ENCODER, a_gpios),
    GPIO_DT_SPEC_GET(ENCODER, b_gpios),
};

static bool released;

static int on_activity(const zmk_event_t *eh) {
    const struct zmk_activity_state_changed *ev = as_zmk_activity_state_changed(eh);
    if (ev == NULL) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    if (ev->state == ZMK_ACTIVITY_SLEEP) {
        for (int i = 0; i < ARRAY_SIZE(pins); i++) {
            gpio_pin_interrupt_configure_dt(&pins[i], GPIO_INT_DISABLE);
            gpio_pin_configure_dt(&pins[i], GPIO_DISCONNECTED);
        }
        released = true;
    } else if (released) {
        for (int i = 0; i < ARRAY_SIZE(pins); i++) {
            gpio_pin_configure_dt(&pins[i], GPIO_INPUT);
            gpio_pin_interrupt_configure_dt(&pins[i], GPIO_INT_EDGE_BOTH);
        }
        released = false;
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(aun44_encoder_sleep, on_activity);
ZMK_SUBSCRIPTION(aun44_encoder_sleep, zmk_activity_state_changed);
