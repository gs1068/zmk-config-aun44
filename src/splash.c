#include <stdio.h>
#include <string.h>

#include "panel_window.h"
#include "splash.h"
#include "splash_parts.h"

#define MS_PER_S 1000.0f
#define NAME_RAISE 8
#define VERSION_TOP 46
#define VERSION_DROP 30
#define VERSION_MAX 48
#define ELLIPSIS ".."
#define TWINKLE_RATE 10.0f
#define TWINKLE_ARMS 3
#define TWINKLE_OFF 4
#define TWINKLE_IN 2

static const struct splash_scene *const SCENES[SPLASH_SCENE_COUNT] = {
    [SPLASH_BALL] = &splash_scene_ball,       [SPLASH_BREAKOUT] = &splash_scene_breakout,
    [SPLASH_SLOT] = &splash_scene_slot,       [SPLASH_PARTICLES] = &splash_scene_particles,
    [SPLASH_KEYS] = &splash_scene_keys,       [SPLASH_GLITCH] = &splash_scene_glitch,
    [SPLASH_JACKPOT] = &splash_scene_jackpot, [SPLASH_PART] = &splash_scene_part,
    [SPLASH_MEET] = &splash_scene_meet,       [SPLASH_REST] = &splash_scene_rest,
};

enum splash_opening splash_pick(uint32_t random) {
    if (random % SPLASH_JACKPOT_ODDS == 0) {
        return SPLASH_JACKPOT;
    }
    return (enum splash_opening)((random / SPLASH_JACKPOT_ODDS) % SPLASH_ORDINARY_COUNT);
}

int splash_length_ms(enum splash_opening opening) {
    return (int)(SCENES[opening]->settled * MS_PER_S);
}

void splash_draw(struct splash_canvas *c, enum splash_opening opening, int ms,
                 const char *version) {
    canvas_clear(c, false);
    SCENES[opening]->draw(c, ms / MS_PER_S, version);
    canvas_unclip(c);
}

struct splash_box splash_name_place(void) {
    struct splash_box box = canvas_text_box(&splash_font_big, SPLASH_NAME);
    box.left = (SPLASH_WIDTH - box.width) / 2;
    box.top = SPLASH_HEIGHT / 2 - NAME_RAISE - box.height / 2;
    return box;
}

void splash_name(struct splash_canvas *c, int x, int y, bool ink) {
    canvas_text(c, &splash_font_big, SPLASH_NAME, x, y, ink);
}

void splash_version(struct splash_canvas *c, const char *version, float t, float at) {
    if (t <= at) {
        return;
    }
    char text[VERSION_MAX];
    snprintf(text, sizeof(text), "%s", version);
    int keep = (int)strlen(text);
    while (keep > 0 &&
           canvas_text_box(&splash_font_small, text).width > SPLASH_WIDTH - 2 * PANEL_MARGIN) {
        keep--;
        snprintf(text, sizeof(text), "%.*s%s", keep, version, ELLIPSIS);
    }
    struct splash_box box = canvas_text_box(&splash_font_small, text);
    float q = splash_ease_out((t - at) / SPLASH_VERSION_RISE);
    canvas_text(c, &splash_font_small, text, (SPLASH_WIDTH - box.width) / 2,
                VERSION_TOP + (int)((1.0f - q) * VERSION_DROP), true);
}

static void sparkle(struct splash_canvas *c, int x, int y, int arm) {
    for (int d = -arm; d <= arm; d++) {
        canvas_set(c, x + d, y, true);
        canvas_set(c, x, y + d, true);
    }
}

void splash_twinkle(struct splash_canvas *c, struct splash_box name, float since) {
    int arm = (int)(since * TWINKLE_RATE) % TWINKLE_ARMS + 1;
    sparkle(c, name.left - TWINKLE_OFF, name.top + TWINKLE_IN, arm);
    sparkle(c, name.left + name.width + TWINKLE_OFF - 1, name.top + name.height - TWINKLE_IN - 1,
            TWINKLE_ARMS + 1 - arm);
}

static float clamp01(float t) { return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); }

float splash_ease_out(float t) {
    t = clamp01(t);
    float rest = 1.0f - t;
    return 1.0f - rest * rest * rest;
}

float splash_back_out(float t, float s) {
    t = clamp01(t);
    float u = t - 1.0f;
    return 1.0f + (s + 1.0f) * u * u * u + s * u * u;
}

float splash_unit(uint32_t n) {
    /* splitmix32 */
    n += 0x9e3779b9u;
    n = (n ^ (n >> 16)) * 0x85ebca6bu;
    n = (n ^ (n >> 13)) * 0xc2b2ae35u;
    n ^= n >> 16;
    return (n >> 8) / (float)(1u << 24);
}
