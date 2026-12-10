/* t は始まりからの秒。 */

#pragma once

#include <stdint.h>

#include "splash_canvas.h"

#define SPLASH_NAME "aun44"
#define SPLASH_NAME_LEN ((int)sizeof(SPLASH_NAME) - 1)
#define SPLASH_FPS 25
#define SPLASH_VERSION_RISE 0.3f
#define SPLASH_PI 3.14159265f

struct splash_scene {
    void (*draw)(struct splash_canvas *c, float t, const char *version);
    float settled;
};

struct splash_box splash_name_place(void);
void splash_name(struct splash_canvas *c, int x, int y, bool ink);
void splash_version(struct splash_canvas *c, const char *version, float t, float at);
void splash_twinkle(struct splash_canvas *c, struct splash_box name, float since);
void splash_pair(struct splash_canvas *c, float p, int shake);

static inline int splash_clamp(int v, int low, int high) {
    return v < low ? low : (v > high ? high : v);
}

float splash_ease_out(float t);
float splash_back_out(float t, float s);
float splash_unit(uint32_t n);

extern const struct splash_scene splash_scene_ball;
extern const struct splash_scene splash_scene_breakout;
extern const struct splash_scene splash_scene_particles;
extern const struct splash_scene splash_scene_slot;
extern const struct splash_scene splash_scene_keys;
extern const struct splash_scene splash_scene_glitch;
extern const struct splash_scene splash_scene_jackpot;
extern const struct splash_scene splash_scene_part;
extern const struct splash_scene splash_scene_meet;
extern const struct splash_scene splash_scene_rest;
