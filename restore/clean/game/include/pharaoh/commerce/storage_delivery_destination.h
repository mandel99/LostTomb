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

#endif
