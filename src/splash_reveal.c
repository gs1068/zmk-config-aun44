#include <stdio.h>

#include "splash_parts.h"

static void name_letter(struct splash_box name, int i, int *x, int *y) {
    struct splash_box box = canvas_text_box(&splash_font_big, SPLASH_NAME);
    int pen = 0;
    for (int k = 0; k < i; k++) {
        pen += canvas_glyph(&splash_font_big, (uint8_t)SPLASH_NAME[k])->advance;
    }
    const struct splash_glyph *g = canvas_glyph(&splash_font_big, (uint8_t)SPLASH_NAME[i]);
    *x = name.left + pen + g->left - box.left;
    *y = name.top + g->top - box.top;
}

#define REEL_W 22
#define REEL_H 30
#define REEL_GAP 3
#define REEL_SYMBOLS 10
#define REEL_SPEED 260.0f /* 画素 / 秒 */
#define REEL_SHIFT 37
#define REEL_FIRST_STOP 0.9f
#define REEL_STOP_GAP 0.32f
#define REEL_SETTLE 0.25f
#define REEL_OVERSHOOT 3.0f
#define REEL_DROP 10
#define REEL_FLASH 0.35f
#define REEL_BLINK 12.0f /* 回 / 秒 */
#define REEL_GATHER 0.3f
#define REEL_VERSION 0.6f
#define REELS_DONE (REEL_FIRST_STOP + (SPLASH_NAME_LEN - 1) * REEL_STOP_GAP + REEL_SETTLE)

static const char *const REELS[SPLASH_NAME_LEN] = {
    "a#4%u?n&*@", "u*@an%4?&#", "n%a?4#*u@&", "4&n*a@?#u%", "?4#u&a%n@*",
};

static void reel_symbol(struct splash_canvas *c, int x, char symbol, float top) {
    const struct splash_glyph *g = canvas_glyph(&splash_font_big, (uint8_t)symbol);
    canvas_bitmap(c, &splash_font_big, g, x + (REEL_W - g->width) / 2,
                  (int)top + (REEL_H - g->height) / 2, true);
}

static void draw_slot(struct splash_canvas *c, float t, const char *version) {
    struct splash_box name = splash_name_place();
    int reels_x = (SPLASH_WIDTH - SPLASH_NAME_LEN * REEL_W - (SPLASH_NAME_LEN - 1) * REEL_GAP) / 2;
    int reels_y = name.top + name.height / 2 - REEL_H / 2;
    float done = REELS_DONE;
    float gather = splash_ease_out((t - done - REEL_FLASH) / REEL_GATHER);

    for (int i = 0; i < SPLASH_NAME_LEN; i++) {
        int x = reels_x + i * (REEL_W + REEL_GAP);
        float stop = REEL_FIRST_STOP + i * REEL_STOP_GAP;
        if (t < done + REEL_FLASH) {
            canvas_rect(c, x - 1, reels_y - 2, REEL_W + 2, 1, true);
            canvas_rect(c, x - 1, reels_y + REEL_H + 1, REEL_W + 2, 1, true);
        }
        if (t < stop) {
            canvas_clip(c, x, reels_y, x + REEL_W, reels_y + REEL_H);
            int loop = REEL_H * REEL_SYMBOLS;
            int offset = (int)(t * REEL_SPEED + i * REEL_SHIFT) % loop;
            for (int k = 0; k < REEL_SYMBOLS; k++) {
                reel_symbol(c, x, REELS[i][k], reels_y + (k * REEL_H + offset) % loop - REEL_H);
            }
            canvas_unclip(c);
            continue;
        }
        const struct splash_glyph *g = canvas_glyph(&splash_font_big, (uint8_t)SPLASH_NAME[i]);
        float q = splash_back_out((t - stop) / REEL_SETTLE, REEL_OVERSHOOT);
        int from_x = x + (REEL_W - g->width) / 2;
        int from_y = reels_y + (REEL_H - g->height) / 2 - (int)((1 - q) * REEL_DROP);
        int to_x, to_y;
        name_letter(name, i, &to_x, &to_y);
        if (gather <= 0) {
            canvas_clip(c, x, reels_y, x + REEL_W, reels_y + REEL_H);
        }
        canvas_bitmap(c, &splash_font_big, g, from_x + (int)((to_x - from_x) * gather),
                      from_y + (int)((to_y - from_y) * gather), true);
        canvas_unclip(c);
    }
    if (t > done && t < done + REEL_FLASH && (int)((t - done) * REEL_BLINK) % 2 == 0) {
        canvas_rect(c, reels_x - 3, reels_y - 2, 2, REEL_H + 4, true);
        canvas_rect(c, SPLASH_WIDTH - reels_x + 1, reels_y - 2, 2, REEL_H + 4, true);
    }
    splash_version(c, version, t, done + REEL_VERSION);
}

#define CAP 24
#define CAP_GAP 4
#define CAP_Y 14
#define CAP_SKIRT 10
#define CAP_INSET 3
#define CAP_TOP_H 18
#define CAP_PRESS 3
#define KEY_FIRST 0.35f
#define KEY_GAP_S 0.22f
#define KEY_DOWN 0.12f
#define KEY_CLICK 0.15f
#define CLICK_SPREAD 5
#define CLICK_FROM 6
#define CLICK_LEN 3
#define CAPS_SINK_AT 1.75f
#define CAPS_SINK 0.3f
#define CAPS_SINK_BY 60
#define NAME_RISE_AT 1.95f
#define NAME_RISE 0.4f
#define NAME_RISE_BY 40
#define KEYS_VERSION 2.35f

static void draw_cap(struct splash_canvas *c, int x, int y, char letter, bool down, bool lit) {
    canvas_rect(c, x, y + CAP_SKIRT, CAP, CAP - CAP_SKIRT, false);
    canvas_frame(c, x, y + CAP_SKIRT - 1, CAP, CAP - CAP_SKIRT + 1);

    int top = y + (down ? CAP_PRESS : 0);
    int left = x + CAP_INSET, width = CAP - 2 * CAP_INSET;
    canvas_rect(c, left, top, width, CAP_TOP_H, lit);
    canvas_frame(c, left, top, width, CAP_TOP_H);
    const struct splash_glyph *g = canvas_glyph(&splash_font_small, (uint8_t)letter);
    canvas_bitmap(c, &splash_font_small, g, x + (CAP - g->width) / 2,
                  top + (CAP_TOP_H - g->height) / 2, !lit);
}

static void draw_keys(struct splash_canvas *c, float t, const char *version) {
    struct splash_box name = splash_name_place();
    int caps_x = (SPLASH_WIDTH - SPLASH_NAME_LEN * CAP - (SPLASH_NAME_LEN - 1) * CAP_GAP) / 2;
    int sink = (int)(splash_ease_out((t - CAPS_SINK_AT) / CAPS_SINK) * CAPS_SINK_BY);

    for (int i = 0; i < SPLASH_NAME_LEN; i++) {
        int x = caps_x + i * (CAP + CAP_GAP);
        float since = t - (KEY_FIRST + i * KEY_GAP_S);
        draw_cap(c, x, CAP_Y + sink, SPLASH_NAME[i], since >= 0 && since < KEY_DOWN, since >= 0);
        if (since >= 0 && since < KEY_CLICK) {
            for (int d = -CLICK_SPREAD; d <= CLICK_SPREAD; d += CLICK_SPREAD) {
                canvas_rect(c, x + CAP / 2 + d, CAP_Y - CLICK_FROM, 1, CLICK_LEN, true);
            }
        }
    }
    if (t > NAME_RISE_AT) {
        float q = splash_ease_out((t - NAME_RISE_AT) / NAME_RISE);
        splash_name(c, name.left, name.top + (int)((1 - q) * NAME_RISE_BY), true);
    }
    splash_version(c, version, t, KEYS_VERSION);
}

#define LOG_UNTIL 1.1f
#define LOG_LINE 11
#define LOG_SHOWN 30
#define LOG_SCROLL 90.0f /* 画素 / 秒 */
#define LOG_TYPE 60.0f   /* 行 / 秒 */
#define LOG_CHARS 3.0f   /* 字 / 行の間 */
#define LOG_X 2
#define LOG_TEXT_MAX 24
#define TEAR_UNTIL 1.6f
#define TEAR_SLICES 5
#define TEAR_MAX_H 7
#define TEAR_MIN_H 2
#define TEAR_SHIFT 25
#define TEAR_INVERT 0.35f
#define TEAR_RANDOM 16
#define AFTERSHOCK_FRAME 2
#define AFTERSHOCK_DX 2
#define GLITCH_VERSION 1.9f

static const char *const LOG[] = {
    "zmk boot ........ ok", "nrf52840 @64MHz", "ble: adv start",    "kscan: 44 keys",
    "paw3222: id 0x30",     "ec12: ready",     "split: link L<->R", "lvgl: 160x68 mono",
    "battery: 4.12V",       "usb: hid ready",  "layer: BASE",       "trackball: POINT",
};
#define LOG_COUNT (sizeof(LOG) / sizeof(LOG[0]))

static void scroll_log(struct splash_canvas *c, float t) {
    int loop = LOG_SHOWN * LOG_LINE;
    int scroll = (int)(t * LOG_SCROLL);
    for (int k = 0; k < LOG_SHOWN; k++) {
        int y = ((k * LOG_LINE - scroll) % loop + loop) % loop - LOG_LINE;
        if (y <= -LOG_LINE || y >= SPLASH_HEIGHT) {
            continue;
        }
        int typed = (int)((t * LOG_TYPE - k) * LOG_CHARS);
        if (typed <= 0) {
            continue;
        }
        char text[LOG_TEXT_MAX];
        snprintf(text, sizeof(text), "%.*s", typed, LOG[k % LOG_COUNT]);
        struct splash_box box = canvas_text_box(&splash_font_tiny, text);
        canvas_text(c, &splash_font_tiny, text, LOG_X, y + box.top, true);
    }
}

static void draw_glitch(struct splash_canvas *c, float t, const char *version) {
    struct splash_box name = splash_name_place();
    int frame = (int)(t * SPLASH_FPS);
    if (t < LOG_UNTIL) {
        scroll_log(c, t);
        return;
    }
    splash_name(c, name.left, name.top, true);
    if (t < TEAR_UNTIL) {
        uint32_t seed = (uint32_t)frame * TEAR_RANDOM;
        for (int s = 0; s < TEAR_SLICES; s++) {
            int y0 = (int)(splash_unit(seed + s * 3) * (SPLASH_HEIGHT - TEAR_MAX_H));
            int h =
                TEAR_MIN_H + (int)(splash_unit(seed + s * 3 + 1) * (TEAR_MAX_H - TEAR_MIN_H + 1));
            int dx = -TEAR_SHIFT + (int)(splash_unit(seed + s * 3 + 2) * (2 * TEAR_SHIFT + 1));
            for (int y = y0; y < y0 + h; y++) {
                canvas_roll_row(c, y, dx);
            }
        }
        if (splash_unit(seed + TEAR_RANDOM - 1) < TEAR_INVERT) {
            canvas_invert(c);
        }
        return;
    }
    if (frame == (int)(TEAR_UNTIL * SPLASH_FPS) + AFTERSHOCK_FRAME) {
        for (int y = 0; y < SPLASH_HEIGHT; y++) {
            canvas_roll_row(c, y, AFTERSHOCK_DX);
        }
    }
    splash_version(c, version, t, GLITCH_VERSION);
}

const struct splash_scene splash_scene_slot = {draw_slot,
                                               REELS_DONE + REEL_VERSION + SPLASH_VERSION_RISE};

const struct splash_scene splash_scene_keys = {draw_keys, KEYS_VERSION + SPLASH_VERSION_RISE};

const struct splash_scene splash_scene_glitch = {draw_glitch, GLITCH_VERSION + SPLASH_VERSION_RISE};
