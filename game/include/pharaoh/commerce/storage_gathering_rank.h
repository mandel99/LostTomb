#ifndef PHARAOH_COMMERCE_STORAGE_GATHERING_RANK_H
#define PHARAOH_COMMERCE_STORAGE_GATHERING_RANK_H

#include <stdint.h>

typedef struct PharaohStorageGatheringOperations {
    void *user_data;
    int32_t (*storage_amount)(void *, int32_t building, int32_t resource);     /* 0x0045D510 */
    int32_t (*gathering_source)(void *, int32_t building, int32_t resource, int32_t flags); /* 0x0045BB50 */
} PharaohStorageGatheringOperations;

typedef struct PharaohStorageGatheringContext {
    const uint8_t *buildings;               /* 0x007999D8, stride 0x108 */
    const uint8_t *storage_policies;        /* 0x007900C2, 0xC4 per slot BYTE +0xC1 */
    const uint8_t *players;                 /* 0x00EA1870, stride 0x49D8, stop +0x2A88 */
    const uint32_t *current_player;         /* 0x00EAAC28 */
    int32_t *road_x, *road_y;               /* 0x00D3B4E4/0x00D3B4E0, preserved */
    const int32_t *granary_count;           /* 0x00F53DD8 */
    const int32_t *granary_resources;       /* 0x00F53DDC */
    const int32_t *yard_count;              /* 0x00F53E6C */
    const int32_t *yard_resources;          /* 0x00F53E70 */
} PharaohStorageGatheringContext;

/* Complete typed C translation of Pharaoh.exe 0x0045B880: the two
   resources with the lowest fill percentage among those the granary or yard
   is set to get (policy 2) and that have a gathering source, shifting the
   previous best into the second slot. Outputs keep their inputs otherwise. */
void pharaoh_storage_gathering_rank(const PharaohStorageGatheringContext *c,
    const PharaohStorageGatheringOperations *o, int32_t building, int32_t *first_resource,
    int32_t *second_resource, int32_t *first_percent, int32_t *second_percent,
    int32_t *first_source, int32_t *second_source);

#endif
