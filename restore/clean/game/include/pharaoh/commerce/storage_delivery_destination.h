#ifndef PHARAOH_COMMERCE_STORAGE_DELIVERY_DESTINATION_H
#define PHARAOH_COMMERCE_STORAGE_DELIVERY_DESTINATION_H

#include <stdint.h>

typedef struct PharaohStorageDestinationOperations {
    void *user_data;
    int32_t (*follow_link)(void *, int32_t building);                               /* 0x00475B50 */
    int32_t (*storage_amount)(void *, int32_t building, int32_t resource);          /* 0x0045D510 */
    /* 0x00480180: writes the road tile to 0x00D3B4E4 (x) and 0x00D3B4E0 (y). */
    int32_t (*road_access)(void *, int32_t x, int32_t y, int32_t size);
    int32_t (*nearest)(void *, uint32_t walker, const int32_t *tiles, int32_t count); /* 0x004B28F0, 1-based */
} PharaohStorageDestinationOperations;

typedef struct PharaohStorageDestinationContext {
    const uint8_t *buildings;            /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building;     /* 0x0078D790 */
    const uint8_t *storage_policies;     /* 0x007900C2, 0xC4 per storage slot BYTE +0xC1 */
    const int32_t *model_workers;        /* 0x00705EB8 DWORD, stride 0x28 by type */
    int32_t *understaffed;               /* 0x00D05628 */
    int32_t *road_x, *road_y;            /* 0x00D3B4E4/0x00D3B4E0 */
    const int32_t *map_grid_start;       /* 0x00BCA2D8 */
    int32_t *candidate_count;            /* 0x0096E6B0 */
    int32_t *candidate_tiles;            /* 0x0096E6B4 */
    int32_t *candidate_buildings;        /* 0x00972534 */
} PharaohStorageDestinationContext;

/* Complete typed C translation of Pharaoh.exe 0x0045ACF0: the storage yard
   part (type 0x49) in `network` nearest to the walker that accepts
   `resource` (policy 0 or 2 below its limit, the source only with policy 2),
   is fully staffed and is empty or holds the same resource under 400. EAX is
   the part id (0 none); the road tile is left in 0x00D3B4E4/0x00D3B4E0. */
int32_t pharaoh_storage_delivery_destination(const PharaohStorageDestinationContext *c,
    const PharaohStorageDestinationOperations *o, int32_t source, uint32_t walker,
    int32_t resource, uint32_t network);

typedef struct PharaohFoodDestinationOperations {
    void *user_data;
    /* 0x004806A0: writes the road tile to 0x00D3B4E4 (x) and 0x00D3B4E0 (y). */
    int32_t (*granary_road_access)(void *, int32_t x, int32_t y);
    int32_t (*nearest)(void *, int32_t walker, const int32_t *tiles, int32_t count); /* 0x004B28F0 */
} PharaohFoodDestinationOperations;

typedef struct PharaohFoodDestinationContext {
    PharaohStorageDestinationContext base;   /* buildings, policies, workers, candidates */
    const uint32_t *editor_active;           /* 0x00784BBC */
    const uint8_t *players;                  /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;          /* 0x00EAAC28 */
    uint8_t *walkers;                        /* 0x00BCD5F8, stride 0x184, load WORD +0x74 */
    uint8_t *granaries;                      /* 0x007999D8 written view, pending +0x104/+0x106 */
} PharaohFoodDestinationContext;

/* Complete typed C translation of Pharaoh.exe 0x0045D9E0: the granary
   (0x47/0xBF) in `network` nearest to the walker that accepts food
   `resource` 1..8 (player stop flag +0x2A88 unless `force`): fully staffed,
   policy 0 or 2 below the limit including pending deliveries (+0x104 count,
   +0x106 amount) and WORD +0x56 >= 100. The chosen granary records the
   walker's load (+0x74) as pending; EAX is its id. */
int32_t pharaoh_food_delivery_destination(const PharaohFoodDestinationContext *c,
    const PharaohFoodDestinationOperations *o, int32_t force, int32_t walker, int32_t resource,
    uint32_t network);

#endif
