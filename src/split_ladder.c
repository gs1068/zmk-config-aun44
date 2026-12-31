#include "split_ladder.h"

/* 間隔を伸ばした分だけ飛ばせる回数を減らし、相手が黙ってよい時間を変えない */
static const struct {
    int64_t after_ms;
    uint16_t stretch;
} LADDER[SPLIT_LADDER_STAGES] = {
    {0, 1},
    {15000, 2},
    {30000, 4},
    {60000, SPLIT_LADDER_LONGEST},
};

int split_ladder_pick(int64_t idle_ms) {
    for (int i = SPLIT_LADDER_STAGES - 1; i > 0; i--) {
        if (idle_ms >= LADDER[i].after_ms) {
            return i;
        }
    }
    return 0;
}

int64_t split_ladder_starts_ms(int stage) { return LADDER[stage].after_ms; }

struct split_stage split_ladder_at(int stage, uint16_t base_interval, uint16_t base_latency) {
    uint16_t stretch = LADDER[stage].stretch;
    return (struct split_stage){
        .interval = stretch * base_interval,
        .latency = base_latency / stretch,
    };
}
