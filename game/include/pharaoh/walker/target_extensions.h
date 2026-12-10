#ifndef PHARAOH_TARGET_EXTENSIONS_H
#define PHARAOH_TARGET_EXTENSIONS_H
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/route_closest.h"
#include "pharaoh/walker/tile_chain.h"
#include "pharaoh/runtime/random_generator.h"
typedef struct PharaohCriminalTargetLive {
    /* Player records 0x49D8 bytes apart. */
    const uint8_t *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    int32_t *count; /* 0x0096E6B0 */
    int32_t *tiles; /* 0x0096E6B4 */
    int32_t *building_ids; /* 0x00972534 */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const PharaohClosestRouteContext *route;
} PharaohCriminalTargetLive;
int32_t pharaoh_criminal_find_target(const PharaohCriminalTargetLive *context,int32_t walker_id); /* 00492650 */
typedef struct PharaohCityHealthSweepLive {
    PharaohBuildingTypeRecord *buildings;
    const int32_t *highest; /* 0x0078D790 */
    PharaohWalkerQueryRecord *walkers;
    PharaohWalkerTileChainContext *tile_chain;
    int16_t *slot_walkers;
    int32_t *countdown; /* 0x0078D7B0 */
    int32_t *interval; /* 0x0078D7AC */
} PharaohCityHealthSweepLive;
void pharaoh_city_health_sweep(const PharaohCityHealthSweepLive *,int32_t); /* 004E7200 */
typedef struct PharaohWalkerRandomActionLive {
    const PharaohWalkerQueryRecord *walkers;
    const PharaohRandomGeneratorContext *random;
    const int32_t *actions; /* 0x005E4EE0, 2 entries */
    void (*apply)(int32_t,int32_t); /* 0x004ECA70 */
} PharaohWalkerRandomActionLive;
void pharaoh_walker_choose_random_action(const PharaohWalkerRandomActionLive *,int32_t); /* 004ECD40 */
#include "pharaoh/monuments/monument_laborer_checks.h"
#include "pharaoh/monuments/laborer_job_finders.h"
typedef int32_t (*PharaohLaborerTombFinder)(void *tomb, int32_t x, int32_t y, int32_t walker);
typedef struct PharaohLaborerPriorityLive {
    PharaohLaborerDispatchContext *dispatch;
    int32_t (*pyramid)(int32_t,int32_t,int32_t); /* 0x004F0190 */
    /* Small, medium, large and grand royal tomb finders (thiscall on the tomb). */
    PharaohLaborerTombFinder tomb[4]; /* 0x00545BE0 0x005590C0 0x00556430 0x0054FB40 */
} PharaohLaborerPriorityLive;
int32_t pharaoh_laborer_find_priority_job(const PharaohLaborerPriorityLive *,int32_t,int32_t,int32_t); /* 004BC1E0 */
typedef struct PharaohPyramidRetargetLive {
    PharaohWalkerQueryRecord *walkers;
    PharaohBuildingTypeRecord *buildings;
    const int32_t *origin; /* 0x00BCA2D8 */
    const int16_t *building_grid; /* 0x00B4E6FC */
    /* 004F3370: adapter MUST preserve full EAX on AL==0, unlike its existing
       uint8_t owner. Do not bind a zero-extending adapter. */
    uint32_t (*find_level_tile_eax)(void *,int32_t,int32_t *,int32_t *,uint8_t);
    void *pyramid;
} PharaohPyramidRetargetLive;
uint32_t pharaoh_pyramid_retarget_worker(const PharaohPyramidRetargetLive *,int32_t); /* 004F4320 */
#endif
