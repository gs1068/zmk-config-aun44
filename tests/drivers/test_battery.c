/* ZMK の battery.c は SENSOR_CHAN_GAUGE_STATE_OF_CHARGE を先に試すので、それだけ返す。 */

#define DT_DRV_COMPAT aun44_test_battery

#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

struct test_battery_config {
    const int32_t *levels;
    size_t count;
};

struct test_battery_data {
    size_t next;
    int32_t level;
};

static int test_battery_fetch(const struct device *dev, enum sensor_channel chan) {
    const struct test_battery_config *config = dev->config;
    struct test_battery_data *data = dev->data;

    if (chan != SENSOR_CHAN_ALL && chan != SENSOR_CHAN_GAUGE_STATE_OF_CHARGE) {
        return -ENOTSUP;
    }
    data->level = config->levels[data->next];
    if (data->next + 1 < config->count) {
        data->next++;
    }
    return 0;
}

static int test_battery_get(const struct device *dev, enum sensor_channel chan,
                            struct sensor_value *val) {
    const struct test_battery_data *data = dev->data;

    if (chan != SENSOR_CHAN_GAUGE_STATE_OF_CHARGE) {
        return -ENOTSUP;
    }
    val->val1 = data->level;
    val->val2 = 0;
    return 0;
}

static const struct sensor_driver_api test_battery_api = {
    .sample_fetch = test_battery_fetch,
    .channel_get = test_battery_get,
};

#define TEST_BATTERY_INST(n)                                                                       \
    static const int32_t test_battery_levels_##n[] = DT_INST_PROP(n, levels);                      \
    static const struct test_battery_config test_battery_config_##n = {                            \
        .levels = test_battery_levels_##n,                                                         \
        .count = ARRAY_SIZE(test_battery_levels_##n),                                              \
    };                                                                                             \
    static struct test_battery_data test_battery_data_##n;                                         \
    DEVICE_DT_INST_DEFINE(n, NULL, NULL, &test_battery_data_##n, &test_battery_config_##n,         \
                          POST_KERNEL, CONFIG_SENSOR_INIT_PRIORITY, &test_battery_api);

DT_INST_FOREACH_STATUS_OKAY(TEST_BATTERY_INST)
