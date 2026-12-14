#pragma once
#include <stdint.h>
typedef struct FertilityRefreshContext {
    const int32_t *width; /* 0x00BCA2D0 */
    const int32_t *height; /* 0x00BCA2D4 */
    void *userData;
    void (*refreshRegion)(void *, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1, uint8_t refreshMeadow); /* 0x00488E90 */
} FertilityRefreshContext;
void MapFertilityRefreshAll(const FertilityRefreshContext *c); /* 0x00489030 */
