#define DT_DRV_COMPAT aun44_input_processor_gesture

#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>

#include <drivers/input_processor.h>
#include <zmk/behavior.h>
#include <zmk/behavior_queue.h>
#include <zmk/event_manager.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/virtual_key_position.h>

#include "gesture.h"

#define GESTURE_TAP_MS 30

struct gesture_driver_config {
    uint8_t index;
    uint8_t layer;
    struct gesture_config gesture;
    const struct zmk_behavior_binding *bindings;
};

struct gesture_driver_data {
    struct gesture_state gesture;
    uint32_t presses;
    uint8_t input_device_index;
};

/* キーを押すたびに数える。 長押しの判定を待つ間に転がした分を、押した時点から数えるため */
static uint32_t presses;
/* ボールの動きと長押しの確定は別のスレッドから来る */
static struct k_spinlock lock;

static void tap(const struct gesture_driver_config *cfg, enum gesture_dir dir,
                uint8_t input_device_index) {
    const struct zmk_behavior_binding_event event = {
        .position =
            ZMK_VIRTUAL_KEY_POSITION_BEHAVIOR_INPUT_PROCESSOR(input_device_index, cfg->index),
        .timestamp = k_uptime_get(),
#if IS_ENABLED(CONFIG_ZMK_SPLIT)
        .source = ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL,
#endif
    };
    zmk_behavior_queue_add(&event, cfg->bindings[dir], true, GESTURE_TAP_MS);
    zmk_behavior_queue_add(&event, cfg->bindings[dir], false, 0);
}

static void take(const struct gesture_driver_config *cfg, struct gesture_driver_data *data) {
    k_spinlock_key_t key = k_spin_lock(&lock);
    const enum gesture_dir dir = gesture_take(&cfg->gesture, &data->gesture, k_uptime_get());
    k_spin_unlock(&lock, key);
    if (dir != GESTURE_NONE) {
        tap(cfg, dir, data->input_device_index);
    }
}

static int gesture_handle_event(const struct device *dev, struct input_event *event,
                                uint32_t param1, uint32_t param2,
                                struct zmk_input_processor_state *state) {
    const struct gesture_driver_config *cfg = dev->config;
    struct gesture_driver_data *data = dev->data;

    if (event->type != INPUT_EV_REL || (event->code != INPUT_REL_X && event->code != INPUT_REL_Y)) {
        return ZMK_INPUT_PROC_CONTINUE;
    }
    k_spinlock_key_t key = k_spin_lock(&lock);
    if (data->presses != presses) {
        data->presses = presses;
        gesture_reset(&data->gesture);
    }
    data->input_device_index = state->input_device_index;
    gesture_feed(&cfg->gesture, &data->gesture, event->code == INPUT_REL_X, event->value,
                 k_uptime_get());
    k_spin_unlock(&lock, key);
    if (!zmk_keymap_layer_active(cfg->layer)) {
        return ZMK_INPUT_PROC_CONTINUE;
    }
    take(cfg, data);
    return ZMK_INPUT_PROC_STOP;
}

static const struct zmk_input_processor_driver_api gesture_driver_api = {
    .handle_event = gesture_handle_event,
};

#define GESTURE_INST(n)                                                                            \
    BUILD_ASSERT(DT_INST_PROP_LEN(n, bindings) == 4, "bindings は右・左・上・下の 4 つ");          \
    static const struct zmk_behavior_binding gesture_bindings_##n[] = {                            \
        LISTIFY(DT_INST_PROP_LEN(n, bindings), ZMK_KEYMAP_EXTRACT_BINDING, (, ), DT_DRV_INST(n))}; \
    static const struct gesture_driver_config gesture_config_##n = {                               \
        .index = n,                                                                                \
        .layer = DT_INST_PROP(n, layer),                                                           \
        .gesture = {.threshold = DT_INST_PROP(n, threshold),                                       \
                    .idle_ms = DT_INST_PROP(n, idle_ms),                                           \
                    .quiet = DT_INST_PROP(n, quiet)},                                              \
        .bindings = gesture_bindings_##n,                                                          \
    };                                                                                             \
    static struct gesture_driver_data gesture_data_##n;                                            \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, &gesture_data_##n, &gesture_config_##n, POST_KERNEL,      \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &gesture_driver_api);

DT_INST_FOREACH_STATUS_OKAY(GESTURE_INST)

#define GESTURE_DEVICE(n) DEVICE_DT_INST_GET(n),

static const struct device *const gestures[] = {DT_INST_FOREACH_STATUS_OKAY(GESTURE_DEVICE)};

/* 長押しが決まる前に転がし終えていても、決まった時点で 1 回押す */
static void on_layer(const struct zmk_layer_state_changed *ev) {
    if (!ev->state) {
        return;
    }
    for (size_t i = 0; i < ARRAY_SIZE(gestures); i++) {
        const struct gesture_driver_config *cfg = gestures[i]->config;
        if (cfg->layer == ev->layer) {
            take(cfg, gestures[i]->data);
        }
    }
}

static int on_event(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *pos = as_zmk_position_state_changed(eh);
    if (pos != NULL) {
        if (pos->state) {
            presses++;
        }
        return ZMK_EV_EVENT_BUBBLE;
    }
    const struct zmk_layer_state_changed *layer = as_zmk_layer_state_changed(eh);
    if (layer != NULL) {
        on_layer(layer);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(aun44_input_processor_gesture, on_event);
ZMK_SUBSCRIPTION(aun44_input_processor_gesture, zmk_position_state_changed);
ZMK_SUBSCRIPTION(aun44_input_processor_gesture, zmk_layer_state_changed);
