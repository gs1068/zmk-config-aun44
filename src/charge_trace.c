#include <zephyr/device.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <hal/nrf_power.h>
#include <hal/nrf_saadc.h>

#if IS_ENABLED(CONFIG_ZMK_DISPLAY)
#include <lvgl.h>
#include <zmk/display.h>
#endif

#include "xiao_plus.h"

LOG_MODULE_REGISTER(trace, LOG_LEVEL_INF);

#define PERIOD_MS 1000
#define DIVIDER_SETTLE_MS 10
#define ADC_BITS 12
#define ADC_CH_VDD 1 /* ZMK の電池の読み取りが 0 を使う */
#define ADC_CH_AIN7 2
#define GUARD_MV 4350
#define GUARD_POLLS 3
#define HISTORY 120
#define DUMP_EVERY_MS 10000
#define BRIDGE_PIN 10

/* P0.10 を揺らしてよいのは、nice!view の SPI が無い右（main の配列）だけ */
#define BRIDGE_TEST                                                                                \
    (DT_NODE_EXISTS(DT_NODELABEL(trackball)) && !DT_NODE_HAS_STATUS(DT_NODELABEL(spi1), okay))

static const struct device *const gpio0 = DEVICE_DT_GET(DT_NODELABEL(gpio0));
static const struct device *const adc = DEVICE_DT_GET(DT_NODELABEL(adc));
static const struct device *const battery = DEVICE_DT_GET(DT_CHOSEN(zmk_battery));

static struct gpio_callback chg_cb;
static atomic_t edges;
static int64_t low_since;
static int64_t low_ms;
static struct k_spinlock lock;

struct reading {
    int64_t at_ms;
    int vbus, chg, low_ms, edges, bat_mv, vdd_mv, ain_on_mv, ain_off_mv, calc_mv, p10_hi_mv,
        p10_lo_mv, guard;
};

static struct reading history[HISTORY];
static int history_len;
static bool guard_tripped;
static int guard_count;

static void on_chg(const struct device *dev, struct gpio_callback *cb, uint32_t pins) {
    const int64_t now = k_uptime_get();
    const bool low = gpio_pin_get_raw(gpio0, XIAO_CHG_PIN) == 0;
    k_spinlock_key_t key = k_spin_lock(&lock);
    if (low && low_since < 0) {
        low_since = now;
    } else if (!low && low_since >= 0) {
        low_ms += now - low_since;
        low_since = -1;
    }
    k_spin_unlock(&lock, key);
    atomic_inc(&edges);
}

static int setup_channel(uint8_t id, uint8_t input) {
    const struct adc_channel_cfg cfg = {
        .gain = ADC_GAIN_1_6,
        .reference = ADC_REF_INTERNAL,
        .acquisition_time = ADC_ACQ_TIME(ADC_ACQ_TIME_MICROSECONDS, 40),
        .channel_id = id,
        .input_positive = input,
    };
    return adc_channel_setup(adc, &cfg);
}

static int read_pin_mv(uint8_t id) {
    int16_t raw;
    struct adc_sequence seq = {
        .channels = BIT(id),
        .buffer = &raw,
        .buffer_size = sizeof(raw),
        .resolution = ADC_BITS,
        .oversampling = 4,
        .calibrate = true,
    };
    if (adc_read(adc, &seq)) {
        return -1;
    }
    int32_t mv = raw;
    adc_raw_to_millivolts(adc_ref_internal(adc), ADC_GAIN_1_6, ADC_BITS, &mv);
    return mv;
}

static int battery_mv(void) {
    struct sensor_value v;
    if (sensor_sample_fetch_chan(battery, SENSOR_CHAN_GAUGE_VOLTAGE) ||
        sensor_channel_get(battery, SENSOR_CHAN_GAUGE_VOLTAGE, &v)) {
        return -1;
    }
    return v.val1 * 1000 + v.val2 / 1000;
}

static int read_divided_mv(void) {
    gpio_pin_set_raw(gpio0, XIAO_READ_BAT_PIN, 0);
    k_sleep(K_MSEC(DIVIDER_SETTLE_MS));
    return read_pin_mv(ADC_CH_AIN7);
}

static struct reading take(void) {
    struct reading r = {.at_ms = k_uptime_get(), .p10_hi_mv = -1, .p10_lo_mv = -1};
    const int64_t now = k_uptime_get();
    k_spinlock_key_t key = k_spin_lock(&lock);
    int64_t ms = low_ms;
    if (low_since >= 0) {
        ms += now - low_since;
        low_since = now;
    }
    low_ms = 0;
    k_spin_unlock(&lock, key);
    r.low_ms = (int)ms;
    r.edges = (int)atomic_set(&edges, 0);
    r.vbus = nrf_power_usbregstatus_vbusdet_get(NRF_POWER) ? 1 : 0;
    r.chg = gpio_pin_get_raw(gpio0, XIAO_CHG_PIN);
    r.bat_mv = battery_mv();
    r.vdd_mv = read_pin_mv(ADC_CH_VDD);
    /* P0.14 は ZMK が open-drain の出力にしてある。 0 で GND に落とし、1 で離す */
    r.ain_on_mv = read_divided_mv();
#if BRIDGE_TEST
    gpio_pin_set_raw(gpio0, BRIDGE_PIN, 1);
    r.p10_hi_mv = read_divided_mv();
    gpio_pin_set_raw(gpio0, BRIDGE_PIN, 0);
    r.p10_lo_mv = read_divided_mv();
#endif
    gpio_pin_set_raw(gpio0, XIAO_READ_BAT_PIN, 1);
    k_sleep(K_MSEC(DIVIDER_SETTLE_MS));
    r.ain_off_mv = read_pin_mv(ADC_CH_AIN7);
    r.calc_mv = r.ain_on_mv < 0 ? -1
                                : r.ain_on_mv * (XIAO_VBAT_R_TOP_KOHM + XIAO_VBAT_R_BOTTOM_KOHM) /
                                      XIAO_VBAT_R_BOTTOM_KOHM;
    guard_count = r.vbus && r.calc_mv > GUARD_MV ? guard_count + 1 : 0;
    if (!guard_tripped && guard_count >= GUARD_POLLS) {
        guard_tripped = true;
        gpio_pin_configure(gpio0, XIAO_HICHG_PIN, GPIO_OUTPUT_HIGH);
    }
    r.guard = guard_tripped;
    return r;
}

static void print(const char *tag, const struct reading *r) {
    LOG_INF("%s t=%lld vbus=%d chg=%d low_ms=%d edges=%d bat_mv=%d vdd_mv=%d ain_on_mv=%d "
            "ain_off_mv=%d calc_mv=%d p10_hi_mv=%d p10_lo_mv=%d guard=%d",
            tag, r->at_ms / 1000, r->vbus, r->chg, r->low_ms, r->edges, r->bat_mv, r->vdd_mv,
            r->ain_on_mv, r->ain_off_mv, r->calc_mv, r->p10_hi_mv, r->p10_lo_mv, r->guard);
}

static void dump(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(dump_work, dump);

static void dump(struct k_work *work) {
    for (int i = 0; i < history_len; i++) {
        print("hist", &history[i]);
        k_sleep(K_MSEC(5));
    }
    k_work_schedule(&dump_work, K_MSEC(DUMP_EVERY_MS));
}

#if IS_ENABLED(CONFIG_ZMK_DISPLAY)
static struct reading shown;
static lv_obj_t *label;

static void draw(struct k_work *work) {
    if (!label) {
        label = lv_label_create(lv_layer_top());
        lv_obj_set_style_bg_opa(label, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(label, lv_color_black(), 0);
        lv_obj_set_style_text_color(label, lv_color_white(), 0);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
        lv_obj_align(label, LV_ALIGN_TOP_LEFT, 0, 0);
    }
    lv_label_set_text_fmt(label, "BAT %d  CALC %d\nVDD %d  ON %d\nOFF %d  USB %d CHG %d",
                          shown.bat_mv, shown.calc_mv, shown.vdd_mv, shown.ain_on_mv,
                          shown.ain_off_mv, shown.vbus, shown.chg);
}

static K_WORK_DEFINE(draw_work, draw);
#endif

static void report(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(report_work, report);

static void report(struct k_work *work) {
    static int last_vbus;
    const struct reading r = take();
    if (!r.vbus) {
        if (last_vbus) {
            k_work_cancel_delayable(&dump_work);
            history_len = 0;
        }
        if (history_len < HISTORY) {
            history[history_len++] = r;
        }
    } else {
        print("trace", &r);
        if (!last_vbus && history_len) {
            k_work_schedule(&dump_work, K_NO_WAIT);
        }
    }
    last_vbus = r.vbus;
#if IS_ENABLED(CONFIG_ZMK_DISPLAY)
    if (zmk_display_is_initialized()) {
        shown = r;
        k_work_submit_to_queue(zmk_display_work_q(), &draw_work);
    }
#endif
    k_work_schedule(&report_work, K_MSEC(PERIOD_MS));
}

static int charge_trace_init(void) {
    gpio_pin_configure(gpio0, XIAO_CHG_PIN, GPIO_INPUT | GPIO_PULL_UP);
    low_since = gpio_pin_get_raw(gpio0, XIAO_CHG_PIN) == 0 ? k_uptime_get() : -1;
    gpio_init_callback(&chg_cb, on_chg, BIT(XIAO_CHG_PIN));
    gpio_add_callback(gpio0, &chg_cb);
    gpio_pin_interrupt_configure(gpio0, XIAO_CHG_PIN, GPIO_INT_EDGE_BOTH);
#if BRIDGE_TEST
    gpio_pin_configure(gpio0, BRIDGE_PIN, GPIO_OUTPUT_LOW);
#endif
    if (setup_channel(ADC_CH_VDD, SAADC_CH_PSELP_PSELP_VDD) ||
        setup_channel(ADC_CH_AIN7, SAADC_CH_PSELP_PSELP_AnalogInput7)) {
        LOG_ERR("trace adc setup failed");
    }
    k_work_schedule(&report_work, K_MSEC(PERIOD_MS));
    return 0;
}

SYS_INIT(charge_trace_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
