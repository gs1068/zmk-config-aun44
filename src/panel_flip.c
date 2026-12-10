/* 並びは sharp,ls0xx の横並び（1 行 = 幅/8 バイト）に限る。 */

#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>

#include "panel_flip.h"

#define PANEL_NODE DT_CHOSEN(zephyr_display)
#define PANEL_WIDTH DT_PROP(PANEL_NODE, width)
#define PANEL_HEIGHT DT_PROP(PANEL_NODE, height)

/* LVGL は I1 のバッファの頭に色の表（2 色 × 4 バイト）を置く。 */
#define I1_PALETTE_BYTES 8

static const struct device *const panel = DEVICE_DT_GET(PANEL_NODE);
static uint8_t out[PANEL_WIDTH * PANEL_HEIGHT / BITS_PER_BYTE];

uint8_t panel_flip_bits(uint8_t b) {
    uint8_t flipped = 0;
    for (int i = 0; i < BITS_PER_BYTE; i++) {
        flipped |= ((b >> i) & 1u) << (BITS_PER_BYTE - 1 - i);
    }
    return flipped;
}

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *px_map) {
    struct display_capabilities caps;
    display_get_capabilities(panel, &caps);
    bool mono10 = caps.current_pixel_format == PIXEL_FORMAT_MONO10;
    bool msb_first = caps.screen_info & SCREEN_INFO_MONO_MSB_FIRST;

    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;
    uint32_t row_bytes = w / BITS_PER_BYTE;
    uint32_t stride =
        (w + CONFIG_LV_DRAW_BUF_STRIDE_ALIGN - 1) & ~(CONFIG_LV_DRAW_BUF_STRIDE_ALIGN - 1);
    const uint8_t *src = px_map + I1_PALETTE_BYTES;

    memset(out, mono10 ? 0x00 : 0xFF, row_bytes * h);
    for (uint32_t y = 0; y < h; y++) {
        for (uint32_t x = 0; x < w; x++) {
            uint32_t idx = x + y * stride;
            if (((src[idx / BITS_PER_BYTE] >> (BITS_PER_BYTE - 1 - idx % BITS_PER_BYTE)) & 1u) ==
                0) {
                continue;
            }
            uint32_t fx = w - 1 - x;
            uint32_t fy = h - 1 - y;
            uint8_t bit = msb_first ? BITS_PER_BYTE - 1 - fx % BITS_PER_BYTE : fx % BITS_PER_BYTE;
            uint8_t *byte = &out[fy * row_bytes + fx / BITS_PER_BYTE];
            *byte = mono10 ? (*byte | BIT(bit)) : (*byte & ~BIT(bit));
        }
    }

    const struct display_buffer_descriptor desc = {
        .buf_size = row_bytes * h,
        .width = w,
        .pitch = w,
        .height = h,
        .frame_incomplete = !lv_display_flush_is_last(display),
    };
    display_write(panel, PANEL_WIDTH - 1 - area->x2, PANEL_HEIGHT - 1 - area->y2, &desc, out);
    lv_display_flush_ready(display);
}

void panel_flip_install(lv_display_t *display) { lv_display_set_flush_cb(display, flush); }
