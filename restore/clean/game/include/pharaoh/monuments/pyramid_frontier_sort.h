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
    int32_t *frontier_parts;
    int32_t frontier_count;
    int32_t pyramid_style;
    const PharaohPyramidLayoutEntry *regular_layouts;
    const PharaohPyramidLayoutEntry *mastaba_layouts;
    int32_t sort_origin_x;
    int32_t sort_origin_y;
    PharaohPyramidFrontierSortOperation sort;
    void *sort_user_data;
} PharaohPyramidFrontierSortState;

/* Native entry 0x004F25C0. */
void pharaoh_pyramid_sort_work_list(
    PharaohPyramidFrontierSortState *state);

#endif
