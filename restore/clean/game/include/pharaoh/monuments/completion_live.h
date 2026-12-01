#ifndef PHARAOH_MONUMENTS_COMPLETION_LIVE_H
#define PHARAOH_MONUMENTS_COMPLETION_LIVE_H
#include "pharaoh/monuments/stages.h"
#include "pharaoh/monuments/base_progress.h"
#include "pharaoh/ui/city_ingame_dispatch.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/ui/city_message_publish.h"
typedef struct PharaohMonumentCompletionPlayer {
    uint8_t reserved_0000[0x2988];
    int32_t sphinx_completion_shown;
    uint8_t reserved_298c[0x433a-0x298c];
    int16_t sphinx_stage;
    uint8_t reserved_433c[0x49d8-0x433c];
} PharaohMonumentCompletionPlayer;
_Static_assert(sizeof(PharaohMonumentCompletionPlayer)==0x49d8,"player stride");
_Static_assert(offsetof(PharaohMonumentCompletionPlayer,sphinx_stage)==0x433a && offsetof(PharaohMonumentCompletionPlayer,sphinx_completion_shown)==0x2988,"player fields");
typedef struct PharaohMonumentCompletionContext {
    PharaohBuildingTypeRecord *buildings;
    PharaohMonumentCompletionPlayer *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *pyramid_style; /* 0x005E4EF4 */
    const int32_t *mastaba_parts; /* 0x0056F7EC */
    const int32_t *pyramid_parts; /* 0x0056F7D8 */
    const PharaohPyramidCompletionOperations *pyramid;
    PharaohComplexProgressContext *complex;
    PharaohBaseMonumentProgress *library,*caesareum,*lighthouse,*tombs[4];
    const PharaohCityOverlayRefreshContext *overlay;
    PharaohMapSurfaceContext *surface;
    const PharaohCityMessagePublishContext *message;
    int32_t *event54_popup; /* 0x00E950DC */
} PharaohMonumentCompletionContext;
/* 0x0046F200; checks at most one completed monument per call. */
void pharaoh_monument_check_completion_live(const PharaohMonumentCompletionContext *c);
#endif
