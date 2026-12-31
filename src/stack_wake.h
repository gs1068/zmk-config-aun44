/* 背中合わせで寝る・起きるの決まり。 */

#pragma once

#include <stdbool.h>

#define STACK_APART_GUARD_MS (3 * 60 * 1000)

enum stack_arm {
    STACK_ARM_APART,
    STACK_ARM_STACKED,
};

/* 寝るとき、どちらへ変わったら起こすか */
enum stack_arm stack_arm_for_sleep(bool stacked);
/* 寝る間際に重ね・離しが変わったら起き直す */
bool stack_edge_reboots(bool sleeping);
bool stack_sleep_due(bool stacked, bool usb);
/* 起きたのに触らないまま離れていれば、キーで起きる眠りに入る */
bool stack_guard_due(bool touched, bool stacked, bool usb);
