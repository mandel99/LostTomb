#pragma once

#include "monuments/MausoleumProjection.h"
#include "map/RotatedBuildings.h"
#include "walker/TileChain.h"

typedef struct MausoleumImageContext {
    MapSurfaceContext *surface;
    const MausoleumProjectionContext *projection;
    WalkerQueryRecord *walkers;
    int16_t *slotWalkers;
    const int32_t *currentWalkerId;
    void *userData;
    uint32_t (*queryImage)(void *userData,int32_t building,uint32_t *flags);
    void (*unlinkTile)(void *userData,int32_t walker);
    void (*linkTile)(void *userData,int32_t walker);
    const SpriteLibraryLoadContext *libraries;
    const int32_t *mausoleumSize; /* 0x00E94E18 */
    const uint8_t *animationSet; /* 0x00784CBC */
    void *queryUserData; /* NULL retains userData. */
    void *movementUserData; /* NULL retains userData. */
} MausoleumImageContext;

uint32_t MausoleumQueryImage(MausoleumImageContext *context,
    int32_t building,uint32_t *flags); /* 004DF360 */
/* Bind the actual C query/SG3 loader without changing movement userdata. */
void MausoleumBindImageQuery(MausoleumImageContext *context);
void MausoleumBindTileChains(MausoleumImageContext *context,
    WalkerTileChainContext *chains);

void MausoleumUpdateMap(MausoleumImageContext *context,
    int32_t building); /* 004DFBB0 */
void MausoleumWalkerWorkTick(MausoleumImageContext *context,
    int32_t buildingId, int32_t walkerId, uint8_t doneAction); /* 004E0050 */
void MausoleumRepositionPart(MausoleumImageContext *context,
    int32_t building); /* 004DFD90 */
void RotatedBindMausoleumImage(RotatedBuildingOperations *ops,
    MausoleumImageContext *context);
