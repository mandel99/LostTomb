#ifndef PHARAOH_MONUMENTS_PYRAMID_FRONTIER_SORT_H
#define PHARAOH_MONUMENTS_PYRAMID_FRONTIER_SORT_H

#include <stdint.h>

typedef struct PharaohPyramidBuildingRecord {
    uint8_t reserved_00[6];
    int16_t x;
    int16_t y;
    uint8_t reserved_0a[8];
    int16_t root_offset;
    uint8_t reserved_14[0x40];
    uint8_t size_variant;
    uint8_t reserved_55;
    uint8_t frontier_column;
    uint8_t frontier_row;
    uint8_t reserved_58[0xb0];
} PharaohPyramidBuildingRecord;

typedef struct PharaohPyramidLayoutEntry {
    uint32_t part_offset;
    int32_t position;
} PharaohPyramidLayoutEntry;

typedef void (*PharaohPyramidFrontierSortOperation)(
    void *user_data, int32_t *parts, uint32_t count);

typedef struct PharaohPyramidFrontierSortState {
    PharaohPyramidBuildingRecord *buildings;
    int32_t *frontier_parts;                          /* 0x00EAAC44 */
    int32_t frontier_count;                           /* 0x00EAAF58 */
    int32_t pyramid_style;                            /* 0x005E4EF4 */
    const PharaohPyramidLayoutEntry *regular_layouts; /* 0x005F4B38 */
    const PharaohPyramidLayoutEntry *mastaba_layouts; /* 0x005F5498 */
    int32_t sort_origin_x;                            /* 0x00EAAC40 */
    int32_t sort_origin_y;                            /* 0x00EAAC3C */
    PharaohPyramidFrontierSortOperation sort;         /* CRT qsort 0x00562069, compare 0x004F24B0 */
    void *sort_user_data;
} PharaohPyramidFrontierSortState;

/* Native entry 0x004F25C0. */
void pharaoh_pyramid_sort_work_list(
    PharaohPyramidFrontierSortState *state);

/* Native qsort compare 0x004F24B0: squared distance from the sort origin to a
   part or to its layout pair, whichever is farther; parts farther away sort
   first. The native reads the origin from 0x00EAAC40/0x00EAAC3C. */
struct PharaohMonumentLayoutPair;
int32_t pharaoh_pyramid_frontier_compare(const PharaohPyramidFrontierSortState *state,
    const void *buildings, uint32_t pyramid_style,
    const struct PharaohMonumentLayoutPair *regular_pairs,
    const struct PharaohMonumentLayoutPair *style_five_pairs,
    const int32_t *left, const int32_t *right);

#endif
