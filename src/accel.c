#include "accel.h"

#include <math.h>

void accel_init(const struct accel_curve *curve, struct accel_state *state) {
    *state = (struct accel_state){.factor = curve->min_factor};
}

int32_t accel_factor(const struct accel_curve *curve, int32_t speed) {
    if (speed <= curve->speed_low) {
        return curve->min_factor;
    }
    if (speed >= curve->speed_high) {
        return curve->max_factor;
    }
    return curve->min_factor + (int64_t)(curve->max_factor - curve->min_factor) *
                                   (speed - curve->speed_low) /
                                   (curve->speed_high - curve->speed_low);
}

int32_t accel_scale(int32_t value, int32_t factor, int32_t *rem) {
    const int32_t milli = value * factor + *rem;
    const int32_t out = milli / ACCEL_MILLI;
    *rem = milli - out * ACCEL_MILLI;
    return out;
}

static void on_sync(const struct accel_curve *curve, struct accel_state *state, int64_t now_ms) {
    const int64_t dt = now_ms - state->last_sync_ms;
    state->last_sync_ms = now_ms;
    if (dt > ACCEL_IDLE_MS) {
        state->speed = 0;
    } else {
        const float length = sqrtf((float)(state->dx * state->dx + state->dy * state->dy));
        const int32_t speed = (int32_t)(length * ACCEL_MILLI / (dt > 0 ? dt : 1));
        state->speed = (state->speed + speed) / 2;
    }
    state->factor = accel_factor(curve, state->speed);
    state->dx = 0;
    state->dy = 0;
}

int32_t accel_apply(const struct accel_curve *curve, struct accel_state *state, bool is_x,
                    int32_t value, bool sync, int64_t now_ms) {
    if (now_ms - state->last_sync_ms > ACCEL_IDLE_MS) {
        state->factor = curve->min_factor;
        state->rem_x = 0;
        state->rem_y = 0;
    }

    int32_t out;
    if (is_x) {
        state->dx += value;
        out = accel_scale(value, state->factor, &state->rem_x);
    } else {
        state->dy += value;
        out = accel_scale(value, state->factor, &state->rem_y);
    }

    if (sync) {
        on_sync(curve, state, now_ms);
    }
    return out;
}
