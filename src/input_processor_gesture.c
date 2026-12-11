#define DT_DRV_COMPAT aun44_input_processor_gesture

#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>

#include <drivers/input_processor.h>
#include <zmk/behavior.h>
#include <zmk/behavior_queue.h>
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

static void tap(const struct gesture_driver_config *cfg, enum gesture_dir dir,
                const struct zmk_input_processor_state *state) {
    const struct zmk_behavior_binding_event event = {
        .position = ZMK_VIRTUAL_KEY_POSITION_BEHAVIOR_INPUT_PROCESSOR(state->input_device_index,
                                                                      cfg->index),
        .timestamp = k_uptime_get(),
#if IS_ENABLED(CONFIG_ZMK_SPLIT)
        .source = ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL,
#endif
    };
    zmk_behavior_queue_add(&event, cfg->bindings[dir], true, GESTURE_TAP_MS);
    zmk_behavior_queue_add(&event, cfg->bindings[dir], false, 0);
}

static int gesture_handle_event(const struct device *dev, struct input_event *event,
                                uint32_t param1, uint32_t param2,
                                struct zmk_input_processor_state *state) {
    const struct gesture_driver_config *cfg = dev->config;
    struct gesture_state *data = dev->data;

    if (event->type != INPUT_EV_REL || (event->code != INPUT_REL_X && event->code != INPUT_REL_Y)) {
        return ZMK_INPUT_PROC_CONTINUE;
    }
    if (!zmk_keymap_layer_active(cfg->layer)) {
        gesture_reset(data);
        return ZMK_INPUT_PROC_CONTINUE;
    }
    const enum gesture_dir dir =
        gesture_feed(&cfg->gesture, data, event->code == INPUT_REL_X, event->value, k_uptime_get());
    if (dir != GESTURE_NONE) {
        tap(cfg, dir, state);
    }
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
        .gesture = {.threshold = DT_INST_PROP(n, threshold), .idle_ms = DT_INST_PROP(n, idle_ms)}, \
        .bindings = gesture_bindings_##n,                                                          \
    };                                                                                             \
    static struct gesture_state gesture_state_##n;                                                 \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, &gesture_state_##n, &gesture_config_##n, POST_KERNEL,     \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &gesture_driver_api);

DT_INST_FOREACH_STATUS_OKAY(GESTURE_INST)
