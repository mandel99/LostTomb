#pragma once

#include <stdint.h>

typedef struct PyramidBuildingRecord {
    uint8_t reserved00[6];
    int16_t x;
    int16_t y;
    uint8_t reserved0a[8];
    int16_t rootOffset;
    uint8_t reserved14[0x40];
    uint8_t sizeVariant;
    uint8_t reserved55;
    uint8_t frontierColumn;
    uint8_t frontierRow;
    uint8_t reserved58[0xb0];
} PyramidBuildingRecord;

typedef struct PyramidLayoutEntry {
    uint32_t partOffset;
    int32_t position;
} PyramidLayoutEntry;

typedef void (*PyramidFrontierSortOperation)(
    void *userData, int32_t *parts, uint32_t count);

typedef struct PyramidFrontierSortState {
    PyramidBuildingRecord *buildings;
    int32_t *frontierParts;                          /* 0x00EAAC44 */
    int32_t frontierCount;                           /* 0x00EAAF58 */
    int32_t pyramidStyle;                            /* 0x005E4EF4 */
    const PyramidLayoutEntry *regularLayouts; /* 0x005F4B38 */
    const PyramidLayoutEntry *mastabaLayouts; /* 0x005F5498 */
    int32_t sortOriginX;                            /* 0x00EAAC40 */
    int32_t sortOriginY;                            /* 0x00EAAC3C */
    PyramidFrontierSortOperation sort;         /* CRT qsort 0x00562069, compare 0x004F24B0 */
    void *sortUserData;
} PyramidFrontierSortState;

/* Native entry 0x004F25C0. */
void PyramidSortWorkList(
    PyramidFrontierSortState *state);

/* Native qsort compare 0x004F24B0: squared distance from the sort origin to a
   part or to its layout pair, whichever is farther; parts farther away sort
   first. The native reads the origin from 0x00EAAC40/0x00EAAC3C. */
struct MonumentLayoutPair;
int32_t PyramidFrontierCompare(const PyramidFrontierSortState *state,
    const void *buildings, uint32_t pyramidStyle,
    const struct MonumentLayoutPair *regularPairs,
    const struct MonumentLayoutPair *styleFivePairs,
    const int32_t *left, const int32_t *right);
