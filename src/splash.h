#pragma once

#include <stdint.h>

#include "splash_canvas.h"

enum splash_opening {
    SPLASH_BALL,
    SPLASH_BREAKOUT,
    SPLASH_SLOT,
    SPLASH_PARTICLES,
    SPLASH_KEYS,
    SPLASH_GLITCH,
    SPLASH_ORDINARY_COUNT,
    SPLASH_JACKPOT = SPLASH_ORDINARY_COUNT,
    SPLASH_OPENING_COUNT,
    SPLASH_PART = SPLASH_OPENING_COUNT,
    SPLASH_MEET,
    SPLASH_REST,
    SPLASH_SCENE_COUNT,
};

#define SPLASH_JACKPOT_ODDS 44
#define SPLASH_FRAME_MS 40
#define SPLASH_HOLD_MS 1200

enum splash_opening splash_pick(uint32_t random);

int splash_length_ms(enum splash_opening opening);

void splash_draw(struct splash_canvas *c, enum splash_opening opening, int ms, const char *version);
