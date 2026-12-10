/* 変わったときしか出さない。 出し直すと右の寝るまでの時計が戻り、右が寝なくなる。 */

#pragma once

#include <stdbool.h>

#include "charge_state.h"

#define CHARGE_STABLE_POLLS 2
#define CHARGE_PLUG_POLLS 5

struct charge_filter {
    enum aun44_charge seen;
    int count;
    enum aun44_charge stable;
};

bool charge_filter_step(struct charge_filter *f, enum aun44_charge now);
