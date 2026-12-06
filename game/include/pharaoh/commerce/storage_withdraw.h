#ifndef PHARAOH_COMMERCE_STORAGE_WITHDRAW_H
#define PHARAOH_COMMERCE_STORAGE_WITHDRAW_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/storage_queries.h"

typedef struct PharaohStorageWithdrawContext {
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8, 4000 x 264 */
    /* Player 0's cells; player p adds p*0x49D8 bytes like the native. */
    uint32_t *withdrawn; /* 0x00EA60D0, resource DWORDs */
    uint32_t *stored;    /* 0x00EA6160, resource DWORDs */
    uint32_t *tile_images; /* 0x00B7482C, genuine map image grid */
    const uint32_t *pile_image_first;          /* 0x00F566BC */
    const uint32_t *extended_pile_image_first; /* 0x00F57204 */
    const uint32_t *empty_image;               /* 0x00F566B4 */
    int16_t *city_cursor; /* 0x00EA3FC2 */
} PharaohStorageWithdrawContext;

/* Complete0045B570 and0045B4D0. Actual linked storage records and player
   counters must share their native storage; no normalized building copies. */
int32_t pharaoh_storage_withdraw(PharaohStorageWithdrawContext *,
    int32_t player,int32_t building_id,int32_t resource,int32_t amount);
int32_t pharaoh_storage_withdraw_city(PharaohStorageWithdrawContext *,
    int32_t player,int32_t resource,int32_t amount);
#endif
