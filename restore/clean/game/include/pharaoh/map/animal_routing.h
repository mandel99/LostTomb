#ifndef PHARAOH_MAP_ANIMAL_ROUTING_H
#define PHARAOH_MAP_ANIMAL_ROUTING_H

#include <stdint.h>

#include "pharaoh/editor/validation.h"
#include "pharaoh/map/native_leaf_queries.h"

enum { PHARAOH_ANIMAL_ROUTING_QUEUE_LENGTH = 0xcb10 };

/* Shared routing scratch of the noncitizen/animal and weighted searches. */
typedef struct PharaohAnimalRoutingContext {
    int32_t *distance;          /* 0x00EED760, 0xCB10 DWORDs */
    int32_t *queue;             /* 0x00F203A0, 0xCB10 DWORDs (ring) */
    int32_t *source;            /* 0x00EAE004 */
    int32_t *queue_tail;        /* 0x00EAE008 */
    int32_t *queue_head;        /* 0x00EAE00C */
    int32_t *search_count;      /* 0x00EADFD4 */
    int32_t *weighted_count;    /* 0x00EADFD8 */
    const int8_t *land_routes;  /* 0x00EE0C50, signed route-cost bytes */
    const int8_t *citizen_routes; /* 0x00EC7630 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const PharaohWaterTargetContext *fighting; /* 0x0051AFA0/0x0051AFF0 */
    /* Ring search 0x004EB4C0. */
    const int32_t *map_width;   /* 0x00BCA2D0 */
    const int32_t *map_height;  /* 0x00BCA2D4 */
    int32_t *cursor;            /* 0x00BC9768 */
    const uint8_t *blocked;     /* 0x00AC2D4C */
    const uint32_t *terrain;    /* mapTerrainGrid */
    const PharaohEditorTerrainKindContext *terrain_kind;
} PharaohAnimalRoutingContext;

/* 0x005181C0: breadth-first land reachability from (x, y) to (dest_x,
 * dest_y); EAX is 0/1. */
uint32_t pharaoh_map_routing_animal_can_travel(
    const PharaohAnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t dest_x, int32_t dest_y);
/* 0x0051A420: citizen-grid distance fill. building_id == 0 selects the
 * weighted cheapest-first search bounded by max_steps; EAX is 0/1. */
uint32_t pharaoh_map_routing_weighted_distances(
    const PharaohAnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t dest_x, int32_t dest_y, int32_t building_id, int32_t max_steps);
/* 0x004EB4C0: shrinking square rings around (x, y) for a free tile of the
 * requested terrain kind that is reachable from (x, y). */
uint32_t pharaoh_map_find_reachable_animal_tile(
    const PharaohAnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t radius, int32_t *out_x, int32_t *out_y, int8_t terrain_mode);

#endif
