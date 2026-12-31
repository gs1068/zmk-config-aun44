#include <zephyr/ztest.h>

#include "stack_wake.h"

/* 寝る間際に重ね・離しが何度変わっても、寝たあと次に変わったら起きられるか */
static bool can_wake(bool stacked, int changes) {
    const enum stack_arm arm = stack_arm_for_sleep(stacked);
    for (int i = 0; i < changes; i++) {
        stacked = !stacked;
        if (stack_edge_reboots(true)) {
            return true;
        }
    }
    return arm == stack_arm_for_sleep(stacked);
}

ZTEST(stack_wake, test_重ねて寝たら離したときに起きる) {
    zassert_equal(stack_arm_for_sleep(true), STACK_ARM_APART);
}

ZTEST(stack_wake, test_離したまま寝たら重ねたときに起きる) {
    zassert_equal(stack_arm_for_sleep(false), STACK_ARM_STACKED);
}

ZTEST(stack_wake, test_寝る間際に変わっても起きる手段が残る) {
    for (int changes = 0; changes < 4; changes++) {
        zassert_true(can_wake(true, changes), "重ねて寝る途中で %d 回", changes);
        zassert_true(can_wake(false, changes), "離して寝る途中で %d 回", changes);
    }
}

ZTEST(stack_wake, test_起きているあいだの変化では起き直さない) {
    zassert_false(stack_edge_reboots(false));
}

ZTEST(stack_wake, test_USB_につないでいる間は重ねても寝ない) {
    zassert_true(stack_sleep_due(true, false));
    zassert_false(stack_sleep_due(true, true));
    zassert_false(stack_sleep_due(false, false));
}

ZTEST(stack_wake, test_起きて触らず離れたままならキー待ちで寝る) {
    zassert_true(stack_guard_due(false, false, false));
    zassert_false(stack_guard_due(true, false, false));
    zassert_false(stack_guard_due(false, true, false));
    zassert_false(stack_guard_due(false, false, true));
}

ZTEST_SUITE(stack_wake, NULL, NULL, NULL, NULL, NULL);
