#ifndef PHARAOH_MAP_FERRY_ROUTING_H
#define PHARAOH_MAP_FERRY_ROUTING_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/ring_queue.h"

typedef struct PharaohFerryMapContext {
    const uint32_t *origin;                /* 0x00BCA2D8 */
    const uint32_t *orientation;           /* 0x00BCA2E0 */
    uint32_t *terrain;                     /* 0x00AF598C */
    const uint8_t *water_cost;             /* 0x00ED4140 */
    const uint8_t *tile_random;            /* 0x00ACF85C */
    uint8_t *land_routing;                 /* 0x00EE0C50 */
    const uint32_t (*shore_patterns)[4];   /* 0x005DBDA8 */
    const int32_t *corner_offsets;         /* 0x005CCCC8 */
    const int32_t *ring_offsets;           /* 0x005CC9E0, 24 per size */
    const int32_t (*ring_xy)[2];           /* 0x005CCE98, 24 per size */
    const int32_t *direction_offsets;      /* 0x005F80FC */
    uint32_t *current_tile;                /* 0x00BC9768 */
    uint32_t *adjacent_flags;              /* 0x00BC97C0 */
    int32_t *result_x;                     /* 0x00D3B4E4 */
    int32_t *result_y;                     /* 0x00D3B4E0 */
    uint32_t *distances;                   /* 0x00EED760, 51984 DWORDs */
    uint32_t *queue;                       /* 0x00F203A0, 51984 DWORDs */
    uint32_t *active_tile;                 /* 0x00EAE004 */
    uint32_t *queue_head;                  /* 0x00EAE00C */
    uint32_t *queue_tail;                  /* 0x00EAE008 */
    const uint32_t *random_second_7;       /* 0x00D3B374 */
    uint8_t *temporary_path;               /* 0x00F533C8, 500 bytes */
    uint8_t *route_slots;                  /* 0x00C8AD38, 1000 x 500 bytes */
} PharaohFerryMapContext;

typedef struct PharaohFerryContext {
    PharaohBuildingTypeRecord *buildings;  /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers;     /* 0x00BCD5F8 */
    int16_t *slot_walkers;                 /* 0x00D04E58 */
    PharaohFerryQueueRecord *queues;       /* 0x00EAAF68 */
    PharaohFerryMapContext *map;
} PharaohFerryContext;

/* Complete0047CBD0/004806C0/0051DE70/0051E720. Native fixed arrays,
   lookup tables, border cells and shared scratch must all be genuine. */
uint32_t pharaoh_map_shore_pattern(const PharaohFerryMapContext *,int32_t x,int32_t y);
uint32_t pharaoh_map_water_tile_next_to(PharaohFerryMapContext *,int32_t x,int32_t y,uint32_t size);
uint32_t pharaoh_map_ferry_water_distances(PharaohFerryMapContext *,int32_t x,int32_t y,int32_t end_x,int32_t end_y);
int32_t pharaoh_map_water_path_4dir(PharaohFerryMapContext *,int32_t route,int32_t target_x,int32_t target_y,int32_t x,int32_t y,int32_t variation,uint32_t *output);
/* Complete0043F060/004A3630/004A36B0. */
void pharaoh_ferry_update_tiles(PharaohFerryContext *,int32_t building,uint8_t enabled,int32_t marker);
void pharaoh_ferry_queue_release(PharaohFerryContext *,int32_t building);
void pharaoh_ferry_queues_release(PharaohFerryContext *,int32_t building);
typedef struct PharaohSceneRouting PharaohSceneRouting;
/* Bind actual C implementations to existing scene-routing callbacks. */
void pharaoh_ferry_bind_scene_routing(PharaohSceneRouting *,PharaohFerryContext *);
#endif
