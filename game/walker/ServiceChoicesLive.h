#pragma once
#include "building/TypeQueries.h"
#include "walker/RouteClosest.h"
#include "runtime/TextLoading.h"
#include "map/BuildingAccessQueries.h"
typedef struct ServiceChoicesContext {
    const WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    uint32_t *choices; /* 0x00BC97C0, eight slots */
    const uint32_t *serviceGrid; /* 0x00978D9C */
    const int32_t *serviceByType; /* 0x005DBF70 */
} ServiceChoicesContext;
uint32_t WalkerServiceChoicesLive(const ServiceChoicesContext *,int32_t tile,uint32_t walker); /* 0x0047E340 */
typedef struct RobberTargetContext {
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highest; /* 0x0078D790 */
    const int8_t *warningEntry; /* 0x00E38EA8 */
    const int32_t *resourceAmounts; /* 0x00784E78, index = resource+1 */
    int32_t *count; /* 0x0096E6B0 */
    int32_t *tiles; /* 0x0096E6B4 */
    int32_t *buildingTargets; /* 0x00972534 */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    TextSelection *text;
    const SpecialEntryMap *pyramid;
    const ClosestRouteContext *route;
} RobberTargetContext;
int32_t WalkerRobberTargetLive(const RobberTargetContext *,int32_t walker); /* 0x00492D20 */
