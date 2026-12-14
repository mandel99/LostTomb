#include "population/PlayerCensusLive.h"
#include "core/PercentageScale.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
static int32_t Add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t Sub(int32_t a,int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
_Static_assert(offsetof(BuildingTypeRecord,houseCrimeRisk)==0xe4,"native E4");
_Static_assert(offsetof(BuildingTypeRecord,housePopulation)==0x1c,"native population");
/* 0x004E91E0 */
void PopulationAddDisplacedToCensus(const PlayerCensusLive *c,int32_t player,int32_t people)
{
    ScenarioPlayerRuntime *p=&c->players[player];
    p->displacedPopulation=Sub(p->displacedPopulation,people);
    PopulationAddToCensus(c->peopleAtAge[player],people,c->randomPool,*c->randomPoolIndex);
    p->population=0;
    int32_t total=0;
    for(size_t i=0;i<100;++i) {
        total=Add(p->population,p->peopleAtAge[i]);
        p->population=total;
    }
    if(total>p->highestPopulation) p->highestPopulation=total;
}
/* 0x004E8EC0: sentiment penalty by the share of the population in huts */
int32_t PopulationRatioPenalty(const PlayerCensusLive *c)
{
    const ScenarioPlayerRuntime *p=&c->players[*c->currentPlayer];
    int32_t pct=ScaleValueToPercent(p->populationInHuts,p->population).value;
    p=&c->players[*c->currentPlayer];
    if(p->populationInFineHousing>0) {
        if(pct>56) return 0;
        if(pct>=40) return -3;
        if(pct>=26) return -4;
        return (pct>=10)-6;
    }
    if(p->populationInResidences>0) {
        if(pct>56) return 0;
        if(pct>=40) return -2;
        if(pct>=26) return -3;
        return (pct>=10)-5;
    }
    if(pct>=40) return 0;
    if(pct>=26) return -1;
    return (pct>=10)-3;
}
/* 0x004E8DB0 */
void PopulationUpdateHouseNativeE4(const PlayerCensusLive *c)
{
    const ScenarioPlayerRuntime *p=&c->players[*c->currentPlayer];
    int32_t adjustment=Sub(80,p->happiness)/5, extra=0;
    if(p->templeComplexEnabled!=0 && BuildingGroupIndex(c->buildings,p->templeComplexBuildingId)==1) {
        p=&c->players[*c->currentPlayer];
        if(TempleUpgradePresent(c->buildings,p->templeComplexBuildingId,1)) extra=-2;
    }
    for(int32_t i=1;i<BuildingRecordCount;++i) {
        BuildingTypeRecord *b=&c->buildings[i];
        if(b->state!=BuildingStateInUse || !b->houseSize || !b->housePopulation) continue;
        b->houseCrimeRisk=Add(b->houseCrimeRisk,Add(extra,adjustment));
        if(b->houseCrimeRisk<0) b->houseCrimeRisk=0;
        if(b->houseCrimeRisk>1000) b->houseCrimeRisk=1000;
    }
}
