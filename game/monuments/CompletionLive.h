#pragma once
#include "monuments/Stages.h"
#include "monuments/BaseProgress.h"
#include "ui/CityIngameDispatch.h"
#include "map/SurfaceTiles.h"
#include "ui/CityMessagePublish.h"
typedef struct MonumentCompletionPlayer {
    uint8_t reserved0000[0x2988];
    int32_t sphinxCompletionShown;
    uint8_t reserved298c[0x433a-0x298c];
    int16_t sphinxStage;
    uint8_t reserved433c[0x49d8-0x433c];
} MonumentCompletionPlayer;
_Static_assert(sizeof(MonumentCompletionPlayer)==0x49d8,"player stride");
_Static_assert(offsetof(MonumentCompletionPlayer,sphinxStage)==0x433a && offsetof(MonumentCompletionPlayer,sphinxCompletionShown)==0x2988,"player fields");
typedef struct MonumentCompletionContext {
    BuildingTypeRecord *buildings;
    MonumentCompletionPlayer *players; /* 0x00EA1870 */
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
