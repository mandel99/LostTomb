#pragma once

#include <stdint.h>

enum {
    ServiceVisitChannels = 10,
    ServiceVisitBits = 3,
    ServiceVisitMax = 7,
    ServiceVisitDecayDays = 20
};

typedef struct ServiceVisitDecayState {
    uint32_t *grid;               /* 0x00978D9C */
    int32_t *counter;             /* 0x00BCA344 */
    int32_t rowCount;            /* 0x00BCA2D4 */
    const int32_t *rowOffsets;   /* 0x00BC9804 */
    const int32_t *rowStart;     /* 0x00BC9F24 */
    const int32_t *rowEnd;       /* 0x00BC9B94 */
} ServiceVisitDecayState;

int32_t MapServiceVisitGet(
    const uint32_t *grid, int32_t service, int32_t gridOffset);
void MapServiceVisitIncrement(
    uint32_t *grid, int32_t service, int32_t gridOffset);
void MapServiceVisitDecay(ServiceVisitDecayState *state);
