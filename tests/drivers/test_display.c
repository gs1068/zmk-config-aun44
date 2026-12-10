/* 絵は基板に載せた向き（180° 回した向き）で出す。
   ASCII に限る（模擬のコンソールは長い行を折るので、多バイト文字が割れる）。 */

#define DT_DRV_COMPAT aun44_test_display

#include <string.h>

#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define WIDTH DT_INST_PROP(0, width)
#define HEIGHT DT_INST_PROP(0, height)
#define BITS_PER_BYTE 8
#define ROW_BYTES (WIDTH / BITS_PER_BYTE)

/* LVGL は 1 回の再描画を数回に分けて書くことがある。止んでから絵にする。 */
#define SETTLE_MS 50

static uint8_t frame[HEIGHT][ROW_BYTES];
static uint8_t shown[HEIGHT][ROW_BYTES];

static bool is_black(int x, int y) {
    int px = WIDTH - 1 - x;
    return (frame[HEIGHT - 1 - y][px / BITS_PER_BYTE] & BIT(px % BITS_PER_BYTE)) == 0;
}

static void dump(struct k_work *work) {
    static char line[WIDTH + 1];

    if (memcmp(frame, shown, sizeof(frame)) == 0) {
        return;
    }
    memcpy(shown, frame, sizeof(frame));

    printk("frame begin\n");
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            line[x] = is_black(x, y) ? '#' : ' ';
        }
        line[WIDTH] = '\0';
        printk("frame |%s|\n", line);
    }
    printk("frame end\n");
}

static K_WORK_DELAYABLE_DEFINE(dump_work, dump);

static int test_display_write(const struct device *dev, const uint16_t x, const uint16_t y,
                              const struct display_buffer_descriptor *desc, const void *buf) {
    if (x != 0 || desc->width != WIDTH || y + desc->height > HEIGHT) {
        return -EINVAL;
    }
    memcpy(frame[y], buf, desc->height * ROW_BYTES);
    k_work_reschedule(&dump_work, K_MSEC(SETTLE_MS));
    return 0;
}

static int test_display_noop(const struct device *dev) { return 0; }

static void test_display_get_capabilities(const struct device *dev,
                                          struct display_capabilities *caps) {
    memset(caps, 0, sizeof(*caps));
    caps->x_resolution = WIDTH;
    caps->y_resolution = HEIGHT;
    caps->supported_pixel_formats = PIXEL_FORMAT_MONO01;
    caps->current_pixel_format = PIXEL_FORMAT_MONO01;
    caps->screen_info = SCREEN_INFO_X_ALIGNMENT_WIDTH;
}

static int test_display_set_pixel_format(const struct device *dev,
                                         const enum display_pixel_format pf) {
    return pf == PIXEL_FORMAT_MONO01 ? 0 : -ENOTSUP;
}

static const struct display_driver_api test_display_api = {
    .blanking_on = test_display_noop,
    .blanking_off = test_display_noop,
    .write = test_display_write,
    .get_capabilities = test_display_get_capabilities,
    .set_pixel_format = test_display_set_pixel_format,
};

DEVICE_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_DISPLAY_INIT_PRIORITY,
                      &test_display_api);
