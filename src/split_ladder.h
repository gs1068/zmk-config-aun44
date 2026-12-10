#pragma once

#include <stdint.h>

#define SPLIT_LADDER_STAGES 5
#define SPLIT_LADDER_LONGEST 16

struct split_stage {
    uint16_t interval;
    uint16_t latency;
};

int split_ladder_pick(int64_t idle_ms);
int64_t split_ladder_starts_ms(int stage);
struct split_stage split_ladder_at(int stage, uint16_t base_interval, uint16_t base_latency);
