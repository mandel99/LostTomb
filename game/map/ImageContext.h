#pragma once

#include <stdint.h>
#include <stddef.h>

typedef struct MapImageContextRecord {
    uint8_t neighbors[8]; /* 0/1 requirement;2 is wildcard */
    uint8_t orientationOffsets[4];
    uint8_t value0c;
    uint8_t frameCount;
    union { uint8_t active; uint8_t currentFrame; };
    uint8_t reserved0f;
} MapImageContextRecord;

_Static_assert(sizeof(MapImageContextRecord) == 16,
    "native map image-context record size changed");
_Static_assert(offsetof(MapImageContextRecord,orientationOffsets)==8 &&
    offsetof(MapImageContextRecord,frameCount)==13 &&
    offsetof(MapImageContextRecord,currentFrame)==14,
    "native image-context byte fields");

typedef struct MapImageSelection {
    uint32_t frame;              /* 0x00BC9740 */
    uint32_t recordValue;       /* 0x00BC9744 */
    uint32_t orientationOffset; /* 0x00BC9748 */
} MapImageSelection;

typedef struct MapImageContext {
    const uint32_t *adjacent; /* 0x00BC97C0, eight native DWORD slots */
    int32_t orientation; /* 0x00BCA2E0 */
    MapImageSelection *selection; /* 0x00BC9740 */
} MapImageContext;

/* Native00484BE0 and00484D70. The grouped table contains8*count records. */
int32_t MapImageContextMatch(const MapImageContext *c,
    MapImageContextRecord *records, int32_t count,
    int32_t animation, uint8_t reverse);
int32_t MapImageContextMatchGrouped(const MapImageContext *c,
    MapImageContextRecord *records, int32_t count);

void MapImageContextReset(
    MapImageContextRecord *records, int32_t count);
