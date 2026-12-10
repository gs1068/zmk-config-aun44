/* LVGL の部品で組むとメモリが足りないので、表示の作業キューの上でパネルへ直接書く。 */

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include <zephyr/random/random.h>

#include <zmk/display.h>

#include "panel_flip.h"
#include "splash.h"
#include "splash_panel.h"

#define RANDOM_OPENING (-1)

static const struct device *const panel = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
static struct splash_canvas canvas;
static uint8_t frame[SPLASH_HEIGHT * SPLASH_STRIDE];
static bool sent;
static lv_obj_t *splash_screen;
static void (*on_done)(void);
static enum splash_opening opening;
static int hold;
static int64_t started;

/* 絵の 1 バイトは x の小さい画素が下位ビット。 180° 回すとビットの並びも逆になる */
static void send(void) {
    struct display_capabilities caps;
    display_get_capabilities(panel, &caps);
    bool ink_is_one = caps.current_pixel_format == PIXEL_FORMAT_MONO10;
    bool msb_first = caps.screen_info & SCREEN_INFO_MONO_MSB_FIRST;
    bool changed = false;
    for (int y = 0; y < SPLASH_HEIGHT; y++) {
        for (int i = 0; i < SPLASH_STRIDE; i++) {
            uint8_t ink = canvas.rows[SPLASH_HEIGHT - 1 - y][SPLASH_STRIDE - 1 - i];
            uint8_t b = ink_is_one ? ink : (uint8_t)~ink;
            b = msb_first ? b : panel_flip_bits(b);
            changed |= frame[y * SPLASH_STRIDE + i] != b;
            frame[y * SPLASH_STRIDE + i] = b;
        }
    }
    if (!changed && sent) {
        return;
    }
    const struct display_buffer_descriptor desc = {
        .buf_size = sizeof(frame),
        .width = SPLASH_WIDTH,
        .height = SPLASH_HEIGHT,
        .pitch = SPLASH_WIDTH,
    };
    display_write(panel, 0, 0, &desc, frame);
    sent = true;
}

static void step(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(frame_work, step);

static void step(struct k_work *work) {
    int ms = (int)(k_uptime_get() - started);
    if (lv_scr_act() != splash_screen || ms >= splash_length_ms(opening) + hold) {
        on_done();
        return;
    }
    splash_draw(&canvas, opening, ms, AUN44_FW_VERSION);
    send();
    k_work_reschedule_for_queue(zmk_display_work_q(), &frame_work, K_MSEC(SPLASH_FRAME_MS));
}

void splash_panel_play(lv_obj_t *screen, enum splash_opening scene, int hold_ms,
                       void (*done)(void)) {
    splash_screen = screen;
    on_done = done;
    opening = scene;
    hold = hold_ms;
    started = k_uptime_get();
    k_work_reschedule_for_queue(zmk_display_work_q(), &frame_work, K_MSEC(SPLASH_FRAME_MS));
}

void splash_panel_still(enum splash_opening scene) {
    k_work_cancel_delayable(&frame_work);
    splash_draw(&canvas, scene, splash_length_ms(scene), AUN44_FW_VERSION);
    send();
}

void splash_panel_draw(void (*draw)(struct splash_canvas *c)) {
    k_work_cancel_delayable(&frame_work);
    draw(&canvas);
    send();
}

void splash_panel_start(lv_obj_t *screen, void (*done)(void)) {
    splash_panel_play(screen,
                      CONFIG_AUN44_SPLASH_OPENING == RANDOM_OPENING
                          ? splash_pick(sys_rand32_get())
                          : (enum splash_opening)CONFIG_AUN44_SPLASH_OPENING,
                      SPLASH_HOLD_MS, done);
}
