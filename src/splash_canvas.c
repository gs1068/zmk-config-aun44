#include <string.h>

#include "splash_canvas.h"

#define BITS_PER_BYTE 8

void canvas_clear(struct splash_canvas *c, bool ink) {
    memset(c->rows, ink ? 0xff : 0x00, sizeof(c->rows));
    canvas_unclip(c);
}

void canvas_clip(struct splash_canvas *c, int x0, int y0, int x1, int y1) {
    c->x0 = x0 < 0 ? 0 : x0;
    c->y0 = y0 < 0 ? 0 : y0;
    c->x1 = x1 > SPLASH_WIDTH ? SPLASH_WIDTH : x1;
    c->y1 = y1 > SPLASH_HEIGHT ? SPLASH_HEIGHT : y1;
}

void canvas_unclip(struct splash_canvas *c) { canvas_clip(c, 0, 0, SPLASH_WIDTH, SPLASH_HEIGHT); }

void canvas_set(struct splash_canvas *c, int x, int y, bool ink) {
    if (x < c->x0 || x >= c->x1 || y < c->y0 || y >= c->y1) {
        return;
    }
    uint8_t bit = (uint8_t)(1u << (x % BITS_PER_BYTE));
    if (ink) {
        c->rows[y][x / BITS_PER_BYTE] |= bit;
    } else {
        c->rows[y][x / BITS_PER_BYTE] &= ~bit;
    }
}

bool canvas_get(const struct splash_canvas *c, int x, int y) {
    if (x < 0 || x >= SPLASH_WIDTH || y < 0 || y >= SPLASH_HEIGHT) {
        return false;
    }
    return (c->rows[y][x / BITS_PER_BYTE] >> (x % BITS_PER_BYTE)) & 1u;
}

void canvas_rect(struct splash_canvas *c, int x, int y, int w, int h, bool ink) {
    for (int row = y; row < y + h; row++) {
        for (int col = x; col < x + w; col++) {
            canvas_set(c, col, row, ink);
        }
    }
}

void canvas_frame(struct splash_canvas *c, int x, int y, int w, int h) {
    canvas_rect(c, x, y, w, 1, true);
    canvas_rect(c, x, y + h - 1, w, 1, true);
    canvas_rect(c, x, y, 1, h, true);
    canvas_rect(c, x + w - 1, y, 1, h, true);
}

void canvas_ellipse(struct splash_canvas *c, float cx, float cy, float rx, float ry, bool ink) {
    for (int y = (int)(cy - ry) - 1; y <= (int)(cy + ry) + 1; y++) {
        for (int x = (int)(cx - rx) - 1; x <= (int)(cx + rx) + 1; x++) {
            float dx = (x - cx) / rx;
            float dy = (y - cy) / ry;
            if (dx * dx + dy * dy < 1.0f) {
                canvas_set(c, x, y, ink);
            }
        }
    }
}

void canvas_invert(struct splash_canvas *c) {
    for (int y = 0; y < SPLASH_HEIGHT; y++) {
        for (int i = 0; i < SPLASH_STRIDE; i++) {
            c->rows[y][i] = ~c->rows[y][i];
        }
    }
}

void canvas_roll_row(struct splash_canvas *c, int y, int dx) {
    if (y < 0 || y >= SPLASH_HEIGHT) {
        return;
    }
    bool row[SPLASH_WIDTH];
    for (int x = 0; x < SPLASH_WIDTH; x++) {
        row[x] = canvas_get(c, x, y);
    }
    for (int x = 0; x < SPLASH_WIDTH; x++) {
        int from = ((x - dx) % SPLASH_WIDTH + SPLASH_WIDTH) % SPLASH_WIDTH;
        uint8_t bit = (uint8_t)(1u << (x % BITS_PER_BYTE));
        if (row[from]) {
            c->rows[y][x / BITS_PER_BYTE] |= bit;
        } else {
            c->rows[y][x / BITS_PER_BYTE] &= ~bit;
        }
    }
}

const struct splash_glyph *canvas_glyph(const struct splash_font *font, uint32_t code) {
    for (int i = 0; i < font->count; i++) {
        if (font->glyphs[i].code == code) {
            return &font->glyphs[i];
        }
    }
    return NULL;
}

void canvas_bitmap(struct splash_canvas *c, const struct splash_font *font,
                   const struct splash_glyph *g, int x, int y, bool ink) {
    if (g == NULL) {
        return;
    }
    int stride = (g->width + BITS_PER_BYTE - 1) / BITS_PER_BYTE;
    const uint8_t *bits = font->bits + g->offset;
    for (int row = 0; row < g->height; row++) {
        for (int col = 0; col < g->width; col++) {
            if (bits[row * stride + col / BITS_PER_BYTE] & (0x80u >> (col % BITS_PER_BYTE))) {
                canvas_set(c, x + col, y + row, ink);
            }
        }
    }
}

struct splash_box canvas_text_box(const struct splash_font *font, const char *text) {
    int pen = 0;
    int left = 0, right = 0, top = 0, bottom = 0;
    bool first = true;
    for (const char *p = text; *p != '\0'; p++) {
        const struct splash_glyph *g = canvas_glyph(font, (uint8_t)*p);
        if (g == NULL) {
            continue;
        }
        if (g->width > 0) {
            int gl = pen + g->left, gt = g->top;
            if (first) {
                left = gl, right = gl + g->width, top = gt, bottom = gt + g->height;
                first = false;
            } else {
                left = gl < left ? gl : left;
                right = gl + g->width > right ? gl + g->width : right;
                top = gt < top ? gt : top;
                bottom = gt + g->height > bottom ? gt + g->height : bottom;
            }
        }
        pen += g->advance;
    }
    return (struct splash_box){
        .left = left, .top = top, .width = right - left, .height = bottom - top};
}

void canvas_text(struct splash_canvas *c, const struct splash_font *font, const char *text, int x,
                 int y, bool ink) {
    struct splash_box box = canvas_text_box(font, text);
    int pen = x - box.left;
    for (const char *p = text; *p != '\0'; p++) {
        const struct splash_glyph *g = canvas_glyph(font, (uint8_t)*p);
        if (g == NULL) {
            continue;
        }
        canvas_bitmap(c, font, g, pen + g->left, y - box.top + g->top, ink);
        pen += g->advance;
    }
}
