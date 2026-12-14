#pragma once
#include "building/TypeQueries.h"
#include "commerce/StorageQueries.h"

typedef struct StorageWithdrawContext {
    BuildingTypeRecord *buildings; /* 0x007999D8, 4000 x 264 */
    /* Player 0's cells; player p adds p*0x49D8 bytes like the native. */
    uint32_t *withdrawn; /* 0x00EA60D0, resource DWORDs */
    uint32_t *stored;    /* 0x00EA6160, resource DWORDs */
    uint32_t *tileImages; /* 0x00B7482C, genuine map image grid */
    const uint32_t *pileImageFirst;          /* 0x00F566BC */
    const uint32_t *extendedPileImageFirst; /* 0x00F57204 */
    const uint32_t *emptyImage;               /* 0x00F566B4 */
    int16_t *cityCursor; /* 0x00EA3FC2 */
} StorageWithdrawContext;

/* Complete0045B570 and0045B4D0. Actual linked storage records and player
   counters must share their native storage; no normalized building copies. */
int32_t StorageWithdraw(StorageWithdrawContext *,
    int32_t player,int32_t buildingId,int32_t resource,int32_t amount);
int32_t StorageWithdrawCity(StorageWithdrawContext *,
    int32_t player,int32_t resource,int32_t amount);
