#ifndef PHARAOH_SIMULATION_FLOOD_SIMULATION_H
#define PHARAOH_SIMULATION_FLOOD_SIMULATION_H

#include <stdint.h>

#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/simulation/flood_settings.h"

typedef struct PharaohBuildingTypeRecord PharaohBuildingTypeRecord;

typedef struct PharaohFloodList {
    int32_t count;
    union {
        uint8_t reserved_04[0x0c];
        struct { uint32_t native_04; uint8_t reserved_08[8]; };
        struct {
            int32_t recede_passes, depth;
            struct PharaohFloodWorld *owner;
        };
    };
    union { int32_t head; struct PharaohFloodSortedLink *head_link; };
    union { int32_t tail; struct PharaohFloodSortedLink *tail_link; };
    union { int32_t cursor; struct PharaohFloodTile *cursor_tile; };
} PharaohFloodList;

typedef struct PharaohFloodTile {
    PharaohFloodList *list;
    void *sorted_link;
    int32_t grid_offset;
    int32_t x;
    int32_t y;
    int32_t depth;
    uint8_t is_floodplain;
    uint8_t padding[3];
} PharaohFloodTile;

/* Complete typed translation of native initializer 0x004BD310. */
void pharaoh_flood_simulation_initialize_scale(double *simulation_scale);
void pharaoh_flood_list_construct(PharaohFloodList *list);
void FloodManagerComputeNextFloodQuality(
    PharaohFloodplainSettings *settings,
    const PharaohRandomGeneratorContext *random);
int32_t FloodManagerGetFloodQuality(
    const PharaohFloodplainSettings *settings,
    const PharaohBuildingTypeRecord *buildings,
    int32_t osiris_complex_building_id,
    int16_t osiris_complex_count); /* 0x004BD590 */
/* The month is the flood object 0x00D05720 field +0x32FB0 (0x00D386D0). */
int32_t pharaoh_flood_previous_month(int32_t current_month);
PharaohFloodTile *pharaoh_flood_tile_initialize(
    PharaohFloodTile *tile, int32_t grid_offset, int32_t x, int32_t y,
    int32_t depth, PharaohFloodList *list, uint8_t is_floodplain);

#endif
