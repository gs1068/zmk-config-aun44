#pragma once

#include <zephyr/device.h>
#include <zephyr/input/input.h>

#define CHARGE_INPUT_DEVICE(label)                                                                 \
    COND_CODE_1(DT_NODE_EXISTS(DT_NODELABEL(label)), (DEVICE_DT_GET(DT_NODELABEL(label))), (NULL))

/* 充電の状態も入力として流れる。 人の操作と数えない */
static inline bool charge_input_is_report(const struct input_event *evt) {
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    if (evt->dev == CHARGE_INPUT_DEVICE(left_charge)) {
        return true;
    }
#endif
    return evt->dev == CHARGE_INPUT_DEVICE(charge);
}
