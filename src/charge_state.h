/* 番号を変えない（左右で版がずれても読めるように）。 */

#pragma once

/* Linux の ABS_MISC と同じ番号。 Zephyr には名前が無い。 */
#define AUN44_CHARGE_CODE 0x28

enum aun44_charge {
    AUN44_CHARGE_NO_USB = 0,
    AUN44_CHARGE_CHARGING = 1,
    AUN44_CHARGE_DONE = 2, /* 電池が無い・電源スイッチが OFF も同じ */
};
