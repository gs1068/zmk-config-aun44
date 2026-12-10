/* 字は外接の四角に切り詰めた 1 ビットの絵で、行ごとに上位ビットが左。 */

#pragma once

#include <stdint.h>

struct splash_glyph {
    uint32_t code;
    int8_t left;
    int8_t top;
    uint8_t width;
    uint8_t height;
    uint8_t advance;
    uint16_t offset;
};

struct splash_font {
    const struct splash_glyph *glyphs;
    uint16_t count;
    const uint8_t *bits;
    uint8_t line_height;
};

extern const struct splash_font splash_font_big;
extern const struct splash_font splash_font_small;
extern const struct splash_font splash_font_tiny;
extern const struct splash_font splash_font_kanji;

#define SPLASH_CHAR_A 0x963f  /* 阿 */
#define SPLASH_CHAR_UN 0x543d /* 吽 */
