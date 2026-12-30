/* ボールの速さを縦横べつに変えて保存する（右）。 */

#define DT_DRV_COMPAT aun44_behavior_ball_tune

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
#include <zephyr/sys/util.h>

#include <drivers/behavior.h>
#include <dt-bindings/aun44/ball.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>

#include "ball_state_changed.h"
#include "paw3222.h"

LOG_MODULE_REGISTER(aun44_ball, CONFIG_ZMK_LOG_LEVEL);

ZMK_EVENT_IMPL(aun44_ball_state_changed);

#define SENSOR DT_NODELABEL(trackball)
#define DEFAULT_X DT_PROP(SENSOR, res_cpi)
#define DEFAULT_Y DT_PROP_OR(SENSOR, res_cpi_y, DEFAULT_X)
BUILD_ASSERT(DEFAULT_X % PAW32XX_RES_STEP == 0 && DEFAULT_Y % PAW32XX_RES_STEP == 0,
             "res-cpi は 38 の倍数にする。 センサーが切り捨て、画面の値とずれる");

#define SETTINGS_NAME "aun44/ball"
/* 続けて回している間は書かない。 フラッシュの書き換えを減らす */
#define SAVE_DELAY K_SECONDS(3)

static const struct device *const sensor = DEVICE_DT_GET(SENSOR);

struct cpi {
    uint16_t x;
    uint16_t y;
};

static struct cpi wanted = {DEFAULT_X, DEFAULT_Y};

struct aun44_ball_state_changed aun44_ball_state(void) {
    struct aun44_ball_state_changed state = {0};
    paw32xx_get_resolution(sensor, &state.cpi_x, &state.cpi_y);
    state.pct_x = DIV_ROUND_CLOSEST(state.cpi_x * 100, DEFAULT_X);
    state.pct_y = DIV_ROUND_CLOSEST(state.cpi_y * 100, DEFAULT_Y);
    return state;
}

static void announce(void) { raise_aun44_ball_state_changed(aun44_ball_state()); }

static uint16_t clamp_cpi(int cpi) {
    cpi = cpi / PAW32XX_RES_STEP * PAW32XX_RES_STEP;
    return CLAMP(cpi, PAW32XX_RES_MIN, PAW32XX_RES_MAX);
}

static void apply(void) {
    if (!device_is_ready(sensor)) {
        return;
    }
    int ret = paw32xx_set_resolution(sensor, wanted.x, wanted.y);
    if (ret < 0) {
        LOG_ERR("set resolution: %d", ret);
    }
    announce();
}

static void save(struct k_work *work) {
    int ret = settings_save_one(SETTINGS_NAME, &wanted, sizeof(wanted));
    if (ret < 0) {
        LOG_ERR("save: %d", ret);
    }
}

static K_WORK_DELAYABLE_DEFINE(save_work, save);

static int ball_settings_set(const char *name, size_t len, settings_read_cb read_cb, void *cb_arg) {
    struct cpi loaded;
    if (len != sizeof(loaded) || read_cb(cb_arg, &loaded, sizeof(loaded)) != sizeof(loaded)) {
        return -EINVAL;
    }
    wanted = (struct cpi){clamp_cpi(loaded.x), clamp_cpi(loaded.y)};
    return 0;
}

static int ball_settings_commit(void) {
    apply();
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(aun44_ball, SETTINGS_NAME, NULL, ball_settings_set,
                               ball_settings_commit, NULL);

static int on_pressed(struct zmk_behavior_binding *binding,
                      struct zmk_behavior_binding_event event) {
    switch (binding->param1) {
    case BALL_X_UP:
        wanted.x = clamp_cpi(wanted.x + PAW32XX_RES_STEP);
        break;
    case BALL_X_DN:
        wanted.x = clamp_cpi(wanted.x - PAW32XX_RES_STEP);
        break;
    case BALL_Y_UP:
        wanted.y = clamp_cpi(wanted.y + PAW32XX_RES_STEP);
        break;
    case BALL_Y_DN:
        wanted.y = clamp_cpi(wanted.y - PAW32XX_RES_STEP);
        break;
    case BALL_RESET:
        wanted = (struct cpi){DEFAULT_X, DEFAULT_Y};
        break;
    default:
        return -ENOTSUP;
    }
    apply();
    k_work_reschedule(&save_work, SAVE_DELAY);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_released(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api api = {
    .binding_pressed = on_pressed,
    .binding_released = on_released,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &api);
