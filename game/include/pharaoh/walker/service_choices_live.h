#ifndef PHARAOH_SERVICE_CHOICES_LIVE_H
#define PHARAOH_SERVICE_CHOICES_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/route_closest.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/map/building_access_queries.h"
typedef struct PharaohServiceChoicesContext {
    const PharaohWalkerQueryRecord *walkers; /* 00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 007999D8 */
    const uint32_t *terrain; /* 00AF598C */
    const int16_t *building_ids; /* 00B4E6FC */
    uint32_t *choices; /* 00BC97C0, eight slots */
    const uint32_t *service_grid; /* 00978D9C */
    const int32_t *service_by_type; /* 005DBF70 */
} PharaohServiceChoicesContext;
uint32_t pharaoh_walker_service_choices_live(const PharaohServiceChoicesContext *,int32_t tile,uint32_t walker); /* 0047E340 */
typedef struct PharaohRobberTargetContext {
    PharaohBuildingTypeRecord *buildings; /* 007999D8 */
    const int32_t *highest; /* 0078D790 */
    const int8_t *warning_entry; /* 00E38EA8 */
    const int32_t *resource_amounts; /* 00784E78, index = resource+1 */
    int32_t *count; /* 0096E6B0 */
    int32_t *tiles; /* 0096E6B4 */
    int32_t *building_targets; /* 00972534 */
    const int32_t *grid_origin; /* 00BCA2D8 */
    PharaohTextSelection *text;
    const PharaohSpecialEntryMap *pyramid;
    const PharaohClosestRouteContext *route;
} PharaohRobberTargetContext;
int32_t pharaoh_walker_robber_target_live(const PharaohRobberTargetContext *,int32_t walker); /* 00492D20 */
#endif
