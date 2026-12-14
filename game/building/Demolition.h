#pragma once

#include "building/ConstructionUndo.h"
#include "commerce/StorageQueries.h"
#include "core/RingQueue.h"
#include "map/BridgeRemoval.h"
#include "monuments/PyramidDemolition.h"
#include "population/Displaced.h"
#include "runtime/CityWarning.h"
#include "runtime/SoundEffectRequest.h"
#include "scenario/SceneRouting.h"
#include "ui/WindowStateActions.h"

/* Native BC9698..BC96B7. Coordinates retain the original request order. */
typedef struct DemolitionState {
    int32_t y2,x2,y1,x1;
    uint32_t classes,sensitive,line,pair;
} DemolitionState;
_Static_assert(sizeof(DemolitionState)==32 &&
    offsetof(DemolitionState,classes)==0x10 &&
    offsetof(DemolitionState,pair)==0x1c,"native demolition controls");

typedef struct DemolitionContext {
    MapSurfaceContext *surface;
    const ConstructionUndoContext *backup;
    uint8_t *cleared; /* 0x00AE8E7C, also the live surface canal-water grid. */
    uint32_t *placedCount; /* 0x00BC971C */
    DemolitionState *state; /* 0x00BC9698 */
    const BridgeRemovalContext *bridge;
    const PyramidDemolitionContext *pyramid;
    const DisplacedPopulationContext *displaced;
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    CityWarningContext *warnings;
    SoundEffectRequestState *soundState;
    const DigitalSoundDeviceContext *soundDevice;
    SceneRouting *routing;
    PopupWindowState *popup;
    BuildingStorageRecord *storages; /* 0x007900B8, only inUse is written here. */
    BuildingRepairQueueEntry *shipQueues; /* 0x009783C0, queue ids count from 1 */
    FerryQueueRecord *ferryQueues; /* 0x00EAAF68, state DWORD0, stride224. */
} DemolitionContext;

/* Complete474700/4743F0. Context and backing state must persist until a
 * popup response. All contexts borrow the same world, undo, queues and
 * cursors; active ferries require the real routing providers. Adjacent venue
 * imaging retains its existing native producer domain: direction0/1 and
 * even view0..6; unsupported private stack-image history is unresolved. */
void ConstructionDemolish(const DemolitionContext *,
    int32_t preview,int32_t x1,int32_t y1,int32_t x2,int32_t y2);
void ConstructionRequestDemolition(const DemolitionContext *,
    int32_t preview,int32_t x1,int32_t y1,int32_t x2,int32_t y2);

/* Whole fixed Native callbacks4021D0/2210/2250/2290, logical void. */
void DemolitionConfirmMonument(const DemolitionContext *);
void DemolitionConfirmClass(const DemolitionContext *);
void DemolitionConfirmPair(const DemolitionContext *);
void DemolitionConfirmBridge(const DemolitionContext *);
