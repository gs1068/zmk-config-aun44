/* USB のシリアルを 1200 bps にされたら、UF2 のブートローダーに入る。 */

#include <zephyr/device.h>
#include <zephyr/drivers/uart/cdc_acm.h>
#include <zephyr/kernel.h>
#include <zephyr/retention/bootmode.h>
#include <zephyr/sys/reboot.h>
#include <zephyr/usb/usb_device.h>

#define TOUCH_BAUD 1200
/* 通信速度を変えた要求に USB が応え終わるのを待つ */
#define REBOOT_DELAY_MS 100

static const struct device *const acm =
    DEVICE_DT_GET(DT_COMPAT_GET_ANY_STATUS_OKAY(zephyr_cdc_acm_uart));

static void enter_bootloader(struct k_work *work) {
    bootmode_set(BOOT_MODE_TYPE_BOOTLOADER);
    sys_reboot(SYS_REBOOT_WARM);
}

static K_WORK_DELAYABLE_DEFINE(bootloader_work, enter_bootloader);

static void on_rate(const struct device *dev, uint32_t rate) {
    if (rate == TOUCH_BAUD) {
        k_work_schedule(&bootloader_work, K_MSEC(REBOOT_DELAY_MS));
    }
}

static int uf2_touch_init(void) {
    if (!device_is_ready(acm)) {
        return -ENODEV;
    }
    cdc_acm_dte_rate_callback_set(acm, on_rate);
#if !IS_ENABLED(CONFIG_ZMK_USB)
    usb_enable(NULL);
#endif
    return 0;
}

SYS_INIT(uf2_touch_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
