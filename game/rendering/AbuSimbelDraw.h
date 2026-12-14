#pragma once

#include <stdint.h>
#include "building/TypeQueries.h"

/* Part images are the first images of sprite groups 826 and 827. */
typedef struct AbuSimbelDrawContext {
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    int32_t mapOrientation;                    /* 0x00BCA2E0 */
    int32_t partAImageFirst;                 /* 0x00F57584 */
    int32_t partBImageFirst;                 /* 0x00F5758C */
    void *userData;
    void (*drawImage)(void *userData, int32_t image,
        int32_t x, int32_t y);                  /* 0x0053E590 */
} AbuSimbelDrawContext;

void AbuSimbelDrawBuiltParts(
    const AbuSimbelDrawContext *context,
    int32_t buildingId, int32_t x, int32_t y); /* 0x00401F70 */
