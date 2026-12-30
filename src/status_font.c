/*
 * 画面の札の字（tools/splash_font.py が書き出す。 手で直さない）。
 * Noto Sans JP（SIL OFL 1.1）の字を 1 ビットにしたもの。
 */

#include <lvgl.h>

static const uint8_t bitmap[] = {
    0x18, 0xc1, 0xc7, 0x1c, 0x1c, 0xff, 0xe3, 0x06, 0x0c, 0x60, 0x00, 0x00, 0x00, 0x02, 0x00,
    0x38, 0x03, 0xe0, 0x3f, 0x80, 0x20, 0x01, 0x00, 0x08, 0x00, 0x40, 0x1a, 0xc0, 0x7c, 0x01,
    0xc0, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x22, 0x0f, 0xf8, 0x39, 0x00, 0xcc, 0x07, 0xf0,
    0x77, 0xc7, 0xb6, 0x6f, 0x33, 0x71, 0x9f, 0x9c, 0x7b, 0xc0, 0x08, 0x00,
};

static const lv_font_fmt_txt_glyph_dsc_t glyphs[] = {
    {0},
    {.bitmap_index = 0, .adv_w = 208, .box_w = 13, .box_h = 8, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 13, .adv_w = 208, .box_w = 13, .box_h = 13, .ofs_x = 0, .ofs_y = -2},
    {.bitmap_index = 35, .adv_w = 208, .box_w = 13, .box_h = 13, .ofs_x = 0, .ofs_y = -2},
};

static const uint16_t codes[] = {0, 1, 3758};

static const lv_font_fmt_txt_cmap_t cmaps[] = {{
    .range_start = 0x2194,
    .range_length = 3759,
    .glyph_id_start = 1,
    .unicode_list = codes,
    .list_length = 3,
    .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY,
}};

static const lv_font_fmt_txt_dsc_t dsc = {
    .glyph_bitmap = bitmap,
    .glyph_dsc = glyphs,
    .cmaps = cmaps,
    .cmap_num = 1,
    .bpp = 1,
};

const lv_font_t status_font_kana = {
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
    .line_height = 13,
    .base_line = 2,
    .dsc = &dsc,
};
