/* ZMK が使わない外付けフラッシュを、起動したらすぐ Deep Power-Down にする。 */

#include <zephyr/device.h>
#include <zephyr/init.h>
#include <zephyr/pm/device.h>

static int flash_sleep(void) {
    const struct device *flash = DEVICE_DT_GET(DT_NODELABEL(p25q16h));
    if (device_is_ready(flash)) {
        pm_device_action_run(flash, PM_DEVICE_ACTION_SUSPEND);
    }
    return 0;
}

SYS_INIT(flash_sleep, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
