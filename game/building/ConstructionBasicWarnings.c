#include "building/ConstructionBasicWarnings.h"
#include "map/TerrainFlags.h"
#include <string.h>
#include "ui/WarningIds.h"
#include "ui/MessageTokens.h"
#include "building/BuildingTypeIds.h"

_Static_assert(sizeof(BuildingModelRecord)==40 &&
    offsetof(BuildingModelRecord,laborers)==20 &&
    sizeof(ScenarioPlayerRuntime)==0x49d8,"native model/player strides");

static const ScenarioPlayerRuntime *Player(const ConstructionBasicWarnings *c)
{
    return &c->players[*c->currentPlayer];
}
static void MissingBuilding(const ConstructionBasicWarnings *c,
    int32_t tool,int32_t expected,const int32_t *count,int32_t message)
{
    if(*c->editorActive==1||*c->warnings->redraw)return;
    if(tool==expected&&*count<=0)CityWarningPost(c->warnings,message);
}

/* Complete MapCommitWarnings C with actual live pointers and real post child. */
void ConstructionWarningWorkers(const ConstructionBasicWarnings *c,int32_t tool)
{
    if(*c->editorActive==1)return;
    if(tool==Well||*c->warnings->redraw)return;
    if(c->models[tool].laborers<=0)return;
    if(Player(c)->laborUnfilled<10)return;
    CityWarningPost(c->warnings,WarningCityNeedsMoreWorkers);
}
void ConstructionWarningGranary(const ConstructionBasicWarnings *c,int32_t tool)
{MissingBuilding(c,tool,71,c->granaryCount,WarningBuildBazaarsDistributeFood);}
void ConstructionWarningBooth(const ConstructionBasicWarnings *c,int32_t tool)
{MissingBuilding(c,tool,31,c->boothCount,WarningBuildJugglingSchool);}
void ConstructionWarningBandstand(const ConstructionBasicWarnings *c,int32_t tool)
{MissingBuilding(c,tool,30,c->bandstandCount,WarningBuildConservatory);}
void ConstructionWarningPavilion(const ConstructionBasicWarnings *c,int32_t tool)
{MissingBuilding(c,tool,33,c->pavilionCount,WarningBuildDanceSchool);}
void ConstructionWarningFort(const ConstructionBasicWarnings *c,int32_t tool)
{
    if(*c->editorActive==1||*c->warnings->redraw)return;
    if((tool==FortCharioteers||tool==FortArchers||tool==FortInfantry)&&*c->fortCount<=0)
        CityWarningPost(c->warnings,WarningNeedsWorkingRecruiterConscriptSoldiers);
}
void ConstructionWarningRecruiter(const ConstructionBasicWarnings *c,int32_t tool)
{
    if(*c->editorActive==1||*c->warnings->redraw)return;
    if(tool!=Recruiter)return;
    /* Native signed weapons stock, player48F0+resource10*4. */
    if((int32_t)Player(c)->resourcesStored[MessageResourceWeapons]<=0)CityWarningPost(c->warnings,WarningSoldiersNeedSuppliesWeapons);
}
void ConstructionWarningWell(const ConstructionBasicWarnings *c,
    int32_t tool,int32_t x,int32_t y)
{
    if(*c->editorActive==1||*c->warnings->redraw)return;
    if(tool!=Well)return;
    uint32_t tile=(uint32_t)c->map->origin+(uint32_t)y*228u+(uint32_t)x;
    if(!(c->map->terrain[tile]&TerrainFlagGroundwater))CityWarningPost(c->warnings,WarningNeedsAccessFullWaterLiftOperate);
}

/* Whole native004E3330: invoke the real447530 graph before the actual
 * percentage helper and warning94. No cached scalar query result is used. */
PercentageScaleStatus ConstructionWarningFoodSupply(
    const ConstructionBasicWarnings *c,int32_t tool)
{
    if(*c->editorActive==1||*c->warnings->redraw||tool!=HouseCrudeHut)
        return PercentageScaleValue;
    if(c->players[*c->currentPlayer].population<300)
        return PercentageScaleValue;
    if(*c->nativeMode784bbc!=0)return PercentageScaleValue;
    /* Native pushes this DWORD before447530; retain the cached denominator. */
    const int32_t maximum=Player(c)->foodConsumedLastMonth;
    const FoodSupplyQueryResult supply=CityFoodSupplyQuery(c->foodSupply);
    if(supply.status!=PercentageScaleValue)return supply.status;
    const PercentageScaleResult percent=ScaleValueToPercent(supply.value,maximum);
    if(percent.status!=PercentageScaleValue)return percent.status;
    if(percent.value<=95)CityWarningPost(c->warnings,WarningPeopleAlreadyEatMoreFoodThanThey);
    return PercentageScaleValue;
}

/* Reuse actual complete Rule bodies from PlacementPreviewPredicates.
 * Full native EAX contains masked terrain; only the logical AL is exposed. */
uint8_t ConstructionTerrainRule00405b40(uint32_t terrain)
{return (terrain&UINT32_C(0x20300002))==UINT32_C(0x00100002);}
uint8_t ConstructionTerrainRule00405b60(uint32_t terrain)
{return (terrain&UINT32_C(0x20300002))==2;}
uint8_t ConstructionTerrainRule00405b80(uint32_t terrain)
{return (terrain&TerrainFlagRock)==TerrainFlagRock;}
