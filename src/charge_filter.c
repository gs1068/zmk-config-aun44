#include "charge_filter.h"

bool charge_filter_step(struct charge_filter *f, enum aun44_charge now) {
    f->count = now == f->seen ? f->count + 1 : 1;
    f->seen = now;

    bool plugging = f->stable == AUN44_CHARGE_NO_USB && now != AUN44_CHARGE_NO_USB;
    if (f->count < (plugging ? CHARGE_PLUG_POLLS : CHARGE_STABLE_POLLS) || now == f->stable) {
        return false;
    }
    f->stable = now;
    return true;
}
