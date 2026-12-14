#pragma once
#include "monuments/Stages.h"
#include "monuments/BaseProgress.h"
#include "ui/CityIngameDispatch.h"
#include "map/SurfaceTiles.h"
#include "ui/CityMessagePublish.h"
#include "scenario/PlayerRecord.h"
typedef struct MonumentCompletionContext {
    BuildingTypeRecord *buildings;
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *pyramidStyle; /* 0x005E4EF4 */
    const int32_t *mastabaParts; /* 0x0056F7EC */
    const int32_t *pyramidParts; /* 0x0056F7D8 */
    const PyramidCompletionOperations *pyramid;
    ComplexProgressContext *complex;
    BaseMonumentProgress *library,*caesareum,*lighthouse,*tombs[4];
    const CityOverlayRefreshContext *overlay;
    MapSurfaceContext *surface;
    const CityMessagePublishContext *message;
    int32_t *event54Popup; /* 0x00E950DC */
} MonumentCompletionContext;
/* 0x0046F200; checks at most one completed monument per call. */
void MonumentCheckCompletionLive(const MonumentCompletionContext *c);
