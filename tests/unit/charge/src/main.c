#include <zephyr/ztest.h>

#include "charge_filter.h"

#define POLLS_PER_HOUR 3600

static int feed(struct charge_filter *f, enum aun44_charge now, int n) {
    int reports = 0;
    for (int i = 0; i < n; i++) {
        reports += charge_filter_step(f, now);
    }
    return reports;
}

ZTEST(charge, test_USBが続いてから出す) {
    struct charge_filter f = {0};
    zassert_equal(feed(&f, AUN44_CHARGE_CHARGING, CHARGE_PLUG_POLLS - 1), 0);
    zassert_true(charge_filter_step(&f, AUN44_CHARGE_CHARGING));
    zassert_equal(f.stable, AUN44_CHARGE_CHARGING);
}

ZTEST(charge, test_電池だけのときのVBUSの瞬きは出さない) {
    struct charge_filter f = {0};
    for (int i = 0; i < POLLS_PER_HOUR / CHARGE_PLUG_POLLS; i++) {
        zassert_equal(feed(&f, AUN44_CHARGE_DONE, CHARGE_PLUG_POLLS - 1), 0);
        zassert_equal(feed(&f, AUN44_CHARGE_NO_USB, 1), 0);
    }
    zassert_equal(f.stable, AUN44_CHARGE_NO_USB);
}

ZTEST(charge, test_USBのあいだの変化は早く出す) {
    struct charge_filter f = {0};
    feed(&f, AUN44_CHARGE_CHARGING, CHARGE_PLUG_POLLS);
    zassert_equal(feed(&f, AUN44_CHARGE_DONE, CHARGE_STABLE_POLLS), 1);
    zassert_equal(f.stable, AUN44_CHARGE_DONE);
}

ZTEST(charge, test_揺れは出さない) {
    struct charge_filter f = {0};
    for (int i = 0; i < POLLS_PER_HOUR; i++) {
        zassert_false(charge_filter_step(&f, i % 2 ? AUN44_CHARGE_CHARGING : AUN44_CHARGE_DONE));
    }
    zassert_equal(f.stable, AUN44_CHARGE_NO_USB);
}

ZTEST(charge, test_USBのあいだも変わらなければ出さない) {
    struct charge_filter f = {0};
    feed(&f, AUN44_CHARGE_DONE, CHARGE_PLUG_POLLS);
    zassert_equal(feed(&f, AUN44_CHARGE_DONE, POLLS_PER_HOUR), 0);
    zassert_equal(f.stable, AUN44_CHARGE_DONE);
}

ZTEST(charge, test_電池だけのときは出さない) {
    struct charge_filter f = {0};
    zassert_equal(feed(&f, AUN44_CHARGE_NO_USB, POLLS_PER_HOUR), 0);
}

ZTEST(charge, test_抜いたら一度だけ出す) {
    struct charge_filter f = {0};
    feed(&f, AUN44_CHARGE_CHARGING, CHARGE_PLUG_POLLS);
    zassert_equal(feed(&f, AUN44_CHARGE_NO_USB, POLLS_PER_HOUR), 1);
    zassert_equal(f.stable, AUN44_CHARGE_NO_USB);
}

ZTEST_SUITE(charge, NULL, NULL, NULL, NULL, NULL);
