#pragma once
#include "map/FerryRouting.h"
typedef struct FerryCrossingContext {
    const FerryMapContext *map;
    const uint32_t *origin; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const uint8_t *obstruction; /* 0x00ADC36C */
    const uint32_t *restrictWater; /* 0x00BCA310 */
    uint32_t *direction; /* 0x00BC96E0 */
    uint32_t *length; /* 0x00BC96E4 */
    uint32_t *endpoint; /* 0x00BC96E8 */
    int32_t *step; /* 0x00BC96EC */
    uint32_t *start; /* 0x00BC96F0 */
} FerryCrossingContext;
/* 0x0047F3E0: map must include native border cells. */
void FerryScanCrossing(const FerryCrossingContext *c, int32_t x, int32_t y);
