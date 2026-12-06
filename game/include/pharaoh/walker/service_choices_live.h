#ifndef PHARAOH_SERVICE_CHOICES_LIVE_H
#define PHARAOH_SERVICE_CHOICES_LIVE_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/route_closest.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/map/building_access_queries.h"
typedef struct PharaohServiceChoicesContext {
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *building_ids; /* 0x00B4E6FC */
    uint32_t *choices; /* 0x00BC97C0, eight slots */
    const uint32_t *service_grid; /* 0x00978D9C */
    const int32_t *service_by_type; /* 0x005DBF70 */
} PharaohServiceChoicesContext;
uint32_t pharaoh_walker_service_choices_live(const PharaohServiceChoicesContext *,int32_t tile,uint32_t walker); /* 0x0047E340 */
typedef struct PharaohRobberTargetContext {
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highest; /* 0x0078D790 */
    const int8_t *warning_entry; /* 0x00E38EA8 */
    const int32_t *resource_amounts; /* 0x00784E78, index = resource+1 */
    int32_t *count; /* 0x0096E6B0 */
    int32_t *tiles; /* 0x0096E6B4 */
    int32_t *building_targets; /* 0x00972534 */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    PharaohTextSelection *text;
    const PharaohSpecialEntryMap *pyramid;
    const PharaohClosestRouteContext *route;
} PharaohRobberTargetContext;
int32_t pharaoh_walker_robber_target_live(const PharaohRobberTargetContext *,int32_t walker); /* 0x00492D20 */
#endif
