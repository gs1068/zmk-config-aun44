/* bt_le_scan_start / bt_le_adv_start をリンクのときに差し替える（CMakeLists.txt の --wrap） */

#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(aun44_radio_backoff, CONFIG_ZMK_LOG_LEVEL);

#define FAST_SECONDS 30
#define SCAN_SLOW_INTERVAL 0x0400 /* 640 ms */
#define SCAN_SLOW_WINDOW BT_GAP_SCAN_FAST_WINDOW
/* Apple の決まりは最初の 30 秒を 20 ms。 ZMK の 100〜150 ms だと Mac が見つけるまで待たされる */
#define ADV_FAST_INTERVAL 0x0020

int __real_bt_le_scan_start(const struct bt_le_scan_param *param, bt_le_scan_cb_t cb);
int __real_bt_le_scan_stop(void);
int __real_bt_le_adv_start(const struct bt_le_adv_param *param, const struct bt_data *ad,
                           size_t ad_len, const struct bt_data *sd, size_t sd_len);
int __real_bt_le_adv_stop(void);

static K_MUTEX_DEFINE(lock);

static struct {
    bool on;
    struct bt_le_scan_param param;
    bt_le_scan_cb_t *cb;
} scan;

static void scan_slow(struct k_work *work) {
    k_mutex_lock(&lock, K_FOREVER);
    if (scan.on) {
        struct bt_le_scan_param slow = scan.param;
        slow.interval = SCAN_SLOW_INTERVAL;
        slow.window = SCAN_SLOW_WINDOW;
        __real_bt_le_scan_stop();
        int err = __real_bt_le_scan_start(&slow, scan.cb);
        LOG_DBG("scan slow (%d)", err);
    }
    k_mutex_unlock(&lock);
}

static K_WORK_DELAYABLE_DEFINE(scan_slow_work, scan_slow);

int __wrap_bt_le_scan_start(const struct bt_le_scan_param *param, bt_le_scan_cb_t cb) {
    k_mutex_lock(&lock, K_FOREVER);
    int err = __real_bt_le_scan_start(param, cb);
    scan.on = err == 0;
    if (scan.on) {
        scan.param = *param;
        scan.cb = cb;
        k_work_reschedule(&scan_slow_work, K_SECONDS(FAST_SECONDS));
    }
    k_mutex_unlock(&lock);
    return err;
}

int __wrap_bt_le_scan_stop(void) {
    k_mutex_lock(&lock, K_FOREVER);
    scan.on = false;
    k_work_cancel_delayable(&scan_slow_work);
    int err = __real_bt_le_scan_stop();
    k_mutex_unlock(&lock);
    return err;
}

static struct {
    bool on;
    /* 最後に広告を出したのが遅くする仕事 */
    bool slowed;
    struct bt_le_adv_param param;
    const struct bt_data *ad;
    size_t ad_len;
    const struct bt_data *sd;
    size_t sd_len;
} adv;

static void adv_slow(struct k_work *work) {
    k_mutex_lock(&lock, K_FOREVER);
    if (adv.on) {
        struct bt_le_adv_param slow = adv.param;
        slow.interval_min = BT_GAP_ADV_SLOW_INT_MIN;
        slow.interval_max = BT_GAP_ADV_SLOW_INT_MAX;
        __real_bt_le_adv_stop();
        int err = __real_bt_le_adv_start(&slow, adv.ad, adv.ad_len, adv.sd, adv.sd_len);
        adv.on = err == 0;
        adv.slowed = adv.on;
        LOG_DBG("adv slow (%d)", err);
    }
    k_mutex_unlock(&lock);
}

static K_WORK_DELAYABLE_DEFINE(adv_slow_work, adv_slow);

int __wrap_bt_le_adv_start(const struct bt_le_adv_param *param, const struct bt_data *ad,
                           size_t ad_len, const struct bt_data *sd, size_t sd_len) {
    k_mutex_lock(&lock, K_FOREVER);
    struct bt_le_adv_param fast = *param;
    /* 間隔 0 は指名の高頻度の広告。 1.28 s で自分で終わる */
    if (fast.interval_min != 0) {
        fast.interval_min = ADV_FAST_INTERVAL;
        fast.interval_max = ADV_FAST_INTERVAL;
    }
    int err = __real_bt_le_adv_start(&fast, ad, ad_len, sd, sd_len);
    adv.slowed = false;
    adv.on = err == 0 && param->interval_min != 0;
    if (adv.on) {
        adv.param = *param;
        adv.ad = ad;
        adv.ad_len = ad_len;
        adv.sd = sd;
        adv.sd_len = sd_len;
        k_work_reschedule(&adv_slow_work, K_SECONDS(FAST_SECONDS));
    }
    k_mutex_unlock(&lock);
    return err;
}

int __wrap_bt_le_adv_stop(void) {
    k_mutex_lock(&lock, K_FOREVER);
    adv.on = false;
    adv.slowed = false;
    k_work_cancel_delayable(&adv_slow_work);
    int err = __real_bt_le_adv_stop();
    k_mutex_unlock(&lock);
    return err;
}

/* 繋がると広告は止まるが、ZMK は bt_le_adv_stop を呼ばない。 遅くする仕事で出し直さない */
static void connected(struct bt_conn *conn, uint8_t err) {
    struct bt_conn_info info;
    if (err != 0 || bt_conn_get_info(conn, &info) < 0 || info.role != BT_CONN_ROLE_PERIPHERAL) {
        return;
    }
    k_mutex_lock(&lock, K_FOREVER);
    /* 遅くする仕事が接続の直後に出し直した広告は、ZMK が止めないので、ここで止める */
    if (adv.slowed) {
        __real_bt_le_adv_stop();
    }
    adv.on = false;
    adv.slowed = false;
    k_work_cancel_delayable(&adv_slow_work);
    k_mutex_unlock(&lock);
}

BT_CONN_CB_DEFINE(aun44_radio_backoff_conn) = {
    .connected = connected,
};
