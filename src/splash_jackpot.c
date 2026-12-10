#include <math.h>

#include "panel_window.h"
#include "splash_parts.h"

#define MEET 0.9f
#define SHAKE_FROM 0.4f
#define SHAKE_SPEED 60.0f
#define FLASH 0.25f
#define FLASH_REACH 130.0f
#define FLASH_SQUASH 2.0f
#define NIGHT_AFTER 0.45f
#define NAME_DROP 0.4f
#define NAME_DROP_BY 24
#define NAME_BOUNCE 2.5f
#define TAG "1/44"
#define TAG_FROM 1.6f
#define TAG_BLINK 6.0f /* 回 / 秒 */
#define TAG_STEADY 2.6f
#define TWINKLE_FROM 1.6f
#define JACKPOT_VERSION 2.4f

#define BURST_LIFE 0.7f
#define BURST_TAIL_LIFE 0.45f
#define BURST_RAYS 14
#define BURST_START_R 3.0f
#define BURST_SPEED 32.0f /* 画素 / 秒 */
#define BURST_TAIL 3.0f
#define BURST_FLAT 0.8f
#define BURST_CORE 0.1f

#define LAST_FIREWORK 3.0f

static const struct {
    int x, y;
    float at;
} FIREWORKS[] = {
    {40, 20, 2.0f}, {120, 18, 2.25f}, {80, 12, 2.5f}, {25, 40, 2.8f}, {135, 42, LAST_FIREWORK},
};
#define FIREWORK_COUNT (sizeof(FIREWORKS) / sizeof(FIREWORKS[0]))

static void burst(struct splash_canvas *c, int cx, int cy, float age) {
    if (age < 0 || age > BURST_LIFE) {
        return;
    }
    float r = BURST_START_R + age * BURST_SPEED;
    for (int k = 0; k < BURST_RAYS; k++) {
        float a = k * 2 * SPLASH_PI / BURST_RAYS;
        canvas_set(c, cx + (int)(r * cosf(a)), cy + (int)(r * sinf(a) * BURST_FLAT), true);
        if (age < BURST_TAIL_LIFE && r > BURST_TAIL) {
            float tail = r - BURST_TAIL;
            canvas_set(c, cx + (int)(tail * cosf(a)), cy + (int)(tail * sinf(a) * BURST_FLAT),
                       true);
        }
    }
    if (age < BURST_CORE) {
        canvas_rect(c, cx - 1, cy - 1, 3, 3, true);
    }
}

struct pair {
    const struct splash_glyph *a, *un;
    int y;
};

static void draw_meet(struct splash_canvas *c, float t) {
    int shake = t > SHAKE_FROM ? (int)roundf(sinf(t * SHAKE_SPEED)) : 0;
    splash_pair(c, splash_ease_out(t / MEET), shake);
}

static void draw_flash(struct splash_canvas *c, struct pair k, float t) {
    float reach = (t - MEET) / FLASH * FLASH_REACH;
    canvas_clear(c, true);
    for (int py = 0; py < SPLASH_HEIGHT; py++) {
        for (int px = 0; px < SPLASH_WIDTH; px++) {
            if (hypotf(px - SPLASH_WIDTH / 2.0f, (py - SPLASH_HEIGHT / 2.0f) * FLASH_SQUASH) <
                reach) {
                canvas_set(c, px, py, false);
            }
        }
    }
    canvas_bitmap(c, &splash_font_kanji, k.a, SPLASH_WIDTH / 2 - k.a->width - 1, k.y, true);
    canvas_bitmap(c, &splash_font_kanji, k.un, SPLASH_WIDTH / 2 + 1, k.y, true);
}

static void draw_finale(struct splash_canvas *c, float t, const char *version) {
    struct splash_box name = splash_name_place();
    float q = splash_back_out((t - MEET - FLASH) / NAME_DROP, NAME_BOUNCE);
    splash_name(c, name.left, name.top + (int)((1 - q) * NAME_DROP_BY), true);
    for (unsigned i = 0; i < FIREWORK_COUNT; i++) {
        burst(c, FIREWORKS[i].x, FIREWORKS[i].y, t - FIREWORKS[i].at);
    }
    if (t > TAG_FROM && ((int)(t * TAG_BLINK) % 2 == 0 || t > TAG_STEADY)) {
        struct splash_box tag = canvas_text_box(&splash_font_small, TAG);
        canvas_text(c, &splash_font_small, TAG, SPLASH_WIDTH - tag.width - PANEL_MARGIN,
                    PANEL_MARGIN, true);
    }
    if (t > TWINKLE_FROM) {
        splash_twinkle(c, name, t - TWINKLE_FROM);
    }
    splash_version(c, version, t, JACKPOT_VERSION);
    if (t > MEET + NIGHT_AFTER) {
        canvas_invert(c);
    }
}

static void draw_jackpot(struct splash_canvas *c, float t, const char *version) {
    struct pair k = {
        .a = canvas_glyph(&splash_font_kanji, SPLASH_CHAR_A),
        .un = canvas_glyph(&splash_font_kanji, SPLASH_CHAR_UN),
    };
    k.y = (SPLASH_HEIGHT - k.a->height) / 2;
    if (t < MEET) {
        draw_meet(c, t);
    } else if (t < MEET + FLASH) {
        draw_flash(c, k, t);
    } else {
        draw_finale(c, t, version);
    }
}

const struct splash_scene splash_scene_jackpot = {draw_jackpot, LAST_FIREWORK + BURST_LIFE};
