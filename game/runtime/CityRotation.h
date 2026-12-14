#pragma once

#include "runtime/CityView.h"
#include "runtime/CityWarning.h"
#include "map/NativeLeafQueries.h"
#include "map/RotatedBuildings.h"
#include "scenario/SceneRouting.h"
#include "walker/TileChain.h"

typedef struct CityRotationWalkerContext {
    WalkerTileChainContext *tileChain;
    const BuildingTypeRecord *buildings;
    int16_t *slotWalkers; /* same live slot bank as004B3250 */
    const uint8_t *markedTiles; /* 0x00EBAB20, BYTE per map tile */
    const volatile int32_t *origin; /* 0x00BCA2D8 */
    const volatile int32_t *width; /* 0x00BCA2D0 */
    const volatile int32_t *height; /* 0x00BCA2D4 */
    const volatile uint32_t *currentWalker; /* 0x00D056F8, not the scan ID */
    int32_t *searchTile; /* 0x00BC9768 */
    int32_t *resultX; /* 0x00D3B4E4, same cells as rotation */
    int32_t *resultY; /* 0x00D3B4E0 */
} CityRotationWalkerContext;

typedef struct CityRotationContext {
    CityViewContext *view;
    int32_t *cityOrientation;      /* 0x00E94E04, saved in chunk 33 */
    int32_t *mapOrientation;       /* 0x00BCA2E0 */
    const volatile uint32_t *buttonParameter; /* 0x00D3B198 */
    uint32_t *bridgeTurn;          /* 0x00BC96C8 */
    uint32_t *undoAvailable;       /* 0x00BC9694 */
    uint8_t *redrawRequested;      /* 0x00E38DCA, BYTE */
    int32_t *resultX;              /* 0x00D3B4E4 */
    int32_t *resultY;              /* 0x00D3B4E0 */
    MapSurfaceContext *surface;
    const NativeMapLeafContext *mapLeaf;
    RotatedBuildingContext *rotatedBuildings;
    SceneRouting *routing;
    CityRotationWalkerContext *walkerRepair;
    CityWarningContext *warning;
} CityRotationContext;

/* All referenced objects/pools are borrowed live storage. The map leaf's
 * cornerRotation/bridgeTurn alias cityOrientation/bridgeTurn. Surface
 * orientation and warning orientation alias mapOrientation; every projection
 * consumer uses view->projection. The result cells alias walkerRepair's.
 * Existing rotated-image providers must be bound to the actual complete C
 * adapters and their initialized scene/asset contexts, never substitute ops.
 * No operation is skipped when a required pointer/provider is unavailable. */
void CityViewRotateLeft(CityRotationContext *context); /*00430B20*/
void CityViewRotateRight(CityRotationContext *context); /*00430BE0*/
void CityRotationRepairSentries(CityRotationWalkerContext *context); /*00497B90*/
void CityRotationRebuild(CityRotationContext *context); /*0047D6E0*/
void CityRotateCommand(CityRotationContext *context); /*00409EB0*/
