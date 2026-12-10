#define DT_DRV_COMPAT aun44_test_charge

#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>

#include "../../src/charge_state.h"

struct test_charge_config {
    const int32_t *states;
    const int32_t *at_ms;
    size_t count;
};

struct test_charge_data {
    const struct device *dev;
    struct k_work_delayable work;
    size_t next;
};

static void emit(struct k_work *work) {
    struct k_work_delayable *dwork = k_work_delayable_from_work(work);
    struct test_charge_data *data = CONTAINER_OF(dwork, struct test_charge_data, work);
    const struct test_charge_config *config = data->dev->config;

    input_report_abs(data->dev, AUN44_CHARGE_CODE, config->states[data->next], true, K_NO_WAIT);
    data->next++;
    if (data->next < config->count) {
        k_work_schedule(dwork, K_MSEC(config->at_ms[data->next] - config->at_ms[data->next - 1]));
    }
}

static int test_charge_init(const struct device *dev) {
    const struct test_charge_config *config = dev->config;
    struct test_charge_data *data = dev->data;

    data->dev = dev;
    k_work_init_delayable(&data->work, emit);
    k_work_schedule(&data->work, K_MSEC(config->at_ms[0]));
    return 0;
}

#define TEST_CHARGE_INST(n)                                                                        \
    BUILD_ASSERT(DT_INST_PROP_LEN(n, states) == DT_INST_PROP_LEN(n, at_ms),                        \
                 "states と at-ms は同じ数");                                                      \
    static const int32_t test_charge_states_##n[] = DT_INST_PROP(n, states);                       \
    static const int32_t test_charge_at_ms_##n[] = DT_INST_PROP(n, at_ms);                         \
    static const struct test_charge_config test_charge_config_##n = {                              \
        .states = test_charge_states_##n,                                                          \
        .at_ms = test_charge_at_ms_##n,                                                            \
        .count = ARRAY_SIZE(test_charge_states_##n),                                               \
    };                                                                                             \
    static struct test_charge_data test_charge_data_##n;                                           \
    DEVICE_DT_INST_DEFINE(n, test_charge_init, NULL, &test_charge_data_##n,                        \
                          &test_charge_config_##n, POST_KERNEL, CONFIG_APPLICATION_INIT_PRIORITY,  \
                          NULL);

DT_INST_FOREACH_STATUS_OKAY(TEST_CHARGE_INST)
