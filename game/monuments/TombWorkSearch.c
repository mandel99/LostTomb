#include "monuments/TombWorkSearch.h"
#include <string.h>
#include "building/BuildingStateIds.h"
#include "building/BuildingTypeIds.h"

static int32_t FindWork(MonumentLaborerContext *c, MonumentJobObject *tomb, int32_t walkerId, int16_t type, uint8_t checkStage)
{
    for (int32_t id=1; id<4000; ++id) {
        const BuildingRecord *b=&c->buildings[id];
        if (b->state!=BuildingStateInUse || b->buildingType!=type) continue;
        if (checkStage) {
            if (b->royalTombProgress>=4) continue;
        }
        if (RoyalTombCheckWorkForWalker(c,tomb,id,walkerId,1)) return id;
    }
    return 0;
}

/* 0x00545BE0 */
int32_t TombFindWorkSmall(MonumentLaborerContext *c, MonumentJobObject *tomb, int32_t walkerId)
{
    return FindWork(c,tomb,walkerId,SmallRoyalTomb,0);
}

/* 0x005590C0 */
int32_t TombFindWorkMedium(MonumentLaborerContext *c, MonumentJobObject *tomb, int32_t walkerId)
{
    return FindWork(c,tomb,walkerId,MediumRoyalTomb,0);
}

/* 0x00556430 */
int32_t TombFindWorkLarge(MonumentLaborerContext *c, MonumentJobObject *tomb, int32_t walkerId)
{
    return FindWork(c,tomb,walkerId,LargeRoyalTomb,0);
}

/* 0x0054FB40 */
int32_t TombFindWorkGrand(MonumentLaborerContext *c, MonumentJobObject *tomb, int32_t walkerId)
{
    return FindWork(c,tomb,walkerId,GrandRoyalTomb,1);
}

