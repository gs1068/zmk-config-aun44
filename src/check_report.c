/* 組み立て途中の確認。 確かめた状態を「CHK」の行で USB のシリアルへ送る（tools/check_web.py
 * が読む） */

#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#include <string.h>

#include <zmk/battery.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/sensor_event.h>

#define REPORT_MS 200
#define BALL_DONE 40

#if IS_ENABLED(CONFIG_ZMK_DISPLAY)
#define LAYOUT "niceview"
#else
#define LAYOUT "main"
#endif

#define KEYS 44

/* ボールの向き。 センサーの x・y は、本番では左右・上下とも反転して送る（aun44_right.overlay） */
enum { BALL_UP, BALL_DOWN, BALL_LEFT, BALL_RIGHT, BALL_DIRS };

static struct {
    uint8_t presses[KEYS];
    uint64_t down;
    uint8_t enc_left, enc_right;
    uint8_t ball[BALL_DIRS];
    int32_t ball_x, ball_y;
    int left_level;
} st = {.left_level = -1};

static struct k_spinlock lock;

static int on_event(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *key = as_zmk_position_state_changed(eh);
    K_SPINLOCK(&lock) {
        if (key != NULL && key->position < KEYS) {
            if (key->state) {
                st.presses[key->position]++;
                st.down |= BIT64(key->position);
            } else {
                st.down &= ~BIT64(key->position);
            }
        }
        const struct zmk_sensor_event *enc = as_zmk_sensor_event(eh);
        if (enc != NULL && enc->channel_data_size > 0) {
            int32_t v = enc->channel_data[0].value.val1;
            st.enc_right += v > 0;
            st.enc_left += v < 0;
        }
        const struct zmk_peripheral_battery_state_changed *left =
            as_zmk_peripheral_battery_state_changed(eh);
        if (left != NULL) {
            st.left_level = left->state_of_charge;
        }
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(aun44_check_report, on_event);
ZMK_SUBSCRIPTION(aun44_check_report, zmk_position_state_changed);
ZMK_SUBSCRIPTION(aun44_check_report, zmk_sensor_event);
ZMK_SUBSCRIPTION(aun44_check_report, zmk_peripheral_battery_state_changed);

static void on_ball(struct input_event *evt, void *user_data) {
    ARG_UNUSED(user_data);
    if (evt->type != INPUT_EV_REL) {
        return;
    }
    K_SPINLOCK(&lock) {
        if (evt->code == INPUT_REL_X) {
            st.ball_x += evt->value;
            if (st.ball_x > BALL_DONE || st.ball_x < -BALL_DONE) {
                st.ball[st.ball_x > 0 ? BALL_RIGHT : BALL_LEFT]++;
                st.ball_x = 0;
            }
        } else if (evt->code == INPUT_REL_Y) {
            st.ball_y += evt->value;
            if (st.ball_y > BALL_DONE || st.ball_y < -BALL_DONE) {
                st.ball[st.ball_y > 0 ? BALL_DOWN : BALL_UP]++;
                st.ball_y = 0;
            }
        }
    }
}

INPUT_CALLBACK_DEFINE(DEVICE_DT_GET(DT_NODELABEL(trackball)), on_ball, NULL);

static void report(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(report_work, report);

/* 取りこぼしても次の行で追いつくよう、いつも全部を送る。 回数は 1
 * バイトで回る（ページは前と違えば押したと見る） */
static void report(struct k_work *work) {
    char presses[KEYS * 2 + 1];
    uint64_t down;
    uint8_t left, right, ball[BALL_DIRS];
    int level;
    K_SPINLOCK(&lock) {
        for (int i = 0; i < KEYS; i++) {
            snprintk(&presses[i * 2], 3, "%02x", st.presses[i]);
        }
        down = st.down;
        left = st.enc_left;
        right = st.enc_right;
        memcpy(ball, st.ball, sizeof(ball));
        level = st.left_level;
    }
    printk(
        "CHK state layout=%s presses=%s down=%08x%08x enc=%u,%u ball=%u,%u,%u,%u batL=%d batR=%d\n",
        LAYOUT, presses, (uint32_t)(down >> 32), (uint32_t)down, left, right, ball[BALL_UP],
        ball[BALL_DOWN], ball[BALL_LEFT], ball[BALL_RIGHT], level, zmk_battery_state_of_charge());
    k_work_schedule(&report_work, K_MSEC(REPORT_MS));
}

static int check_report_init(void) {
    k_work_schedule(&report_work, K_MSEC(REPORT_MS));
    return 0;
}

SYS_INIT(check_report_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
