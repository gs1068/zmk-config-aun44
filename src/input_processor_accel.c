#define DT_DRV_COMPAT aun44_input_processor_accel

#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>

#include <drivers/input_processor.h>

#include "accel.h"

static int accel_handle_event(const struct device *dev, struct input_event *event, uint32_t param1,
                              uint32_t param2, struct zmk_input_processor_state *state) {
    if (event->type != INPUT_EV_REL || (event->code != INPUT_REL_X && event->code != INPUT_REL_Y)) {
        return ZMK_INPUT_PROC_CONTINUE;
    }
    event->value = accel_apply(dev->config, dev->data, event->code == INPUT_REL_X, event->value,
                               event->sync, k_uptime_get());
    return ZMK_INPUT_PROC_CONTINUE;
}

static int accel_init_device(const struct device *dev) {
    accel_init(dev->config, dev->data);
    return 0;
}

static const struct zmk_input_processor_driver_api accel_driver_api = {
    .handle_event = accel_handle_event,
};

#define ACCEL_INST(n)                                                                              \
    BUILD_ASSERT(DT_INST_PROP(n, speed_low) < DT_INST_PROP(n, speed_high),                         \
                 "speed-low は speed-high より小さくする");                                        \
    BUILD_ASSERT(DT_INST_PROP(n, smooth) >= 1 && DT_INST_PROP(n, smooth) <= ACCEL_SMOOTH_MAX,      \
                 "smooth は 1 から ACCEL_SMOOTH_MAX");                                             \
    static const struct accel_curve accel_curve_##n = {                                            \
        .min_factor = DT_INST_PROP(n, min_factor),                                                 \
        .max_factor = DT_INST_PROP(n, max_factor),                                                 \
        .speed_low = DT_INST_PROP(n, speed_low),                                                   \
        .speed_high = DT_INST_PROP(n, speed_high),                                                 \
        .smooth = DT_INST_PROP(n, smooth),                                                         \
    };                                                                                             \
    static struct accel_state accel_state_##n;                                                     \
    DEVICE_DT_INST_DEFINE(n, accel_init_device, NULL, &accel_state_##n, &accel_curve_##n,          \
                          POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &accel_driver_api);

DT_INST_FOREACH_STATUS_OKAY(ACCEL_INST)
