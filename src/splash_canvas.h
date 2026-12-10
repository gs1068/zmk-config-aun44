/* ビットが 1 = 墨。 1 行は 20 バイトで、下位ビットが左。 はみ出した所は描かずに捨てる。 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "splash_font.h"

#define SPLASH_WIDTH 160
#define SPLASH_HEIGHT 68
#define SPLASH_STRIDE (SPLASH_WIDTH / 8)

struct splash_canvas {
    uint8_t rows[SPLASH_HEIGHT][SPLASH_STRIDE];
    /* x0 ≦ x < x1・y0 ≦ y < y1 */
    int x0, y0, x1, y1;
};

struct splash_box {
    int left;
    int top;
    int width;
    int height;
};

void canvas_clear(struct splash_canvas *c, bool ink);
void canvas_clip(struct splash_canvas *c, int x0, int y0, int x1, int y1);
void canvas_unclip(struct splash_canvas *c);
void canvas_set(struct splash_canvas *c, int x, int y, bool ink);
bool canvas_get(const struct splash_canvas *c, int x, int y);
void canvas_rect(struct splash_canvas *c, int x, int y, int w, int h, bool ink);
void canvas_frame(struct splash_canvas *c, int x, int y, int w, int h);
void canvas_ellipse(struct splash_canvas *c, float cx, float cy, float rx, float ry, bool ink);
void canvas_invert(struct splash_canvas *c);
void canvas_roll_row(struct splash_canvas *c, int y, int dx);

const struct splash_glyph *canvas_glyph(const struct splash_font *font, uint32_t code);
void canvas_bitmap(struct splash_canvas *c, const struct splash_font *font,
                   const struct splash_glyph *g, int x, int y, bool ink);
struct splash_box canvas_text_box(const struct splash_font *font, const char *text);
void canvas_text(struct splash_canvas *c, const struct splash_font *font, const char *text, int x,
                 int y, bool ink);
