#pragma once

#include <stdint.h>

enum { RoadNetworkRanks = 10 };
typedef struct RoadNetworkRank {
    uint32_t id, size;
} RoadNetworkRank;
