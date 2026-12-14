#pragma once
#include "military/ArmyUpdate.h"
#include "rendering/Minimap.h"
#include "walker/RecordQueries.h"
#include "military/FormationRecord.h"

typedef struct MinimapWalkers {
    const WalkerRecord *walkers; /* 0x00BCD5F8 */
    const FormationRecord *formations; /* 0x00BCB9C8 */
    const int32_t *overlay; /* 0x00E94E0C */
    void *userData;
    int32_t (*walkerMatchesOverlay)(void *,int32_t walker); /*004387D0*/
} MinimapWalkers;

int32_t MinimapWalkerLandKind(const MinimapWalkers *,int32_t walker);
int32_t MinimapWalkerOtherKind(const MinimapWalkers *,int32_t walker);
void MinimapBindWalkers(Minimap *,MinimapWalkers *);
void MinimapBindPixelPair(Minimap *,GraphicsPrimitives *);
