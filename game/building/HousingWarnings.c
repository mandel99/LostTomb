#include "building/HousingWarnings.h"
#include "ui/WarningIds.h"
#include "building/BuildingTypeIds.h"
#include "scenario/PlayerRecord.h"

static void ActualWarningPost(void *user, int32_t message,
    int32_t unusedValue, int32_t unusedExtra)
{
    (void)unusedValue; (void)unusedExtra;
    CityWarningPost((CityWarningContext *)user, message);
}

static ConstructionWarningState WarningInputs(
    const HousingWarningContext *c)
{
    const CityRecord *city=&c->cities[*c->currentPlayer];
    ConstructionWarningState state={0};
    state.editorActive=(uint8_t)(*c->editorActive==1);
    state.missionId=(uint8_t)*c->missionId;
    state.scenarioMode=(int32_t)*c->scenarioMode;
    state.population=city->population;
    state.unemploymentPercentage=city->unemploymentRate;
    state.laborAvailable=city->foodStoredTotal;
    state.laborNeeded=city->foodMonthlyNeed;
    state.showWarning=ActualWarningPost;
    state.userData=c->warnings;
    return state;
}

void HousingWarningUnemployment(const HousingWarningContext *c)
{
    ConstructionWarningState state=WarningInputs(c);
    WarningUnemployment(&state);
}

void HousingWarningLaborNeed(const HousingWarningContext *c)
{
    ConstructionWarningState state=WarningInputs(c);
    WarningLaborNeed(&state);
}

void HousingMigrationPostMessage(
    const HousingWarningContext *c, int32_t tool)
{
    if (*c->editorActive==1) return;
    const CityRecord *city=&c->cities[*c->currentPlayer];
    if (city->population<20) return;
    uint32_t reason=city->migrationReason;
    if (*c->scenarioMode==0 && *c->missionId<2 &&
        (reason==0 || reason==1 || reason==3 || reason==5)) return;
    uint32_t message;
    if (city->migrationState==0) {
        if ((int32_t)(city->kingdomSoldiersPresent+city->enemiesInCity)>3) {
            CityWarningPost(c->warnings,WarningNoOneImmigrateWhileEnemiesPolluteOur); return;
        }
        if (city->migrationNewcomers>=5) {
            if (tool==BuildingNone) CityWarningPost(c->warnings,WarningPeopleImmigratingCity);
            return;
        }
        if (city->refusedImmigrantsToday!=0 || city->roomInHouses<=0) {
            if (tool==BuildingNone) CityWarningPost(c->warnings,WarningLackHousingPreventsImmigration);
            return;
        }
        if (city->migrationPercentage>=80) {
            if (tool==BuildingNone) CityWarningPost(c->warnings,WarningPeopleImmigratingCity);
            return;
        }
        message=city->migrationReason+124u;
    } else {
        if (city->migrationState!=1) return;
        if (city->refusedImmigrantsToday!=0 || city->roomInHouses<=0) {
            if (tool==BuildingNone) CityWarningPost(c->warnings,WarningLackHousingDrivesPeopleFromCity);
            return;
        }
        message=city->migrationReason+131u;
    }
    if (message!=0) CityWarningPost(c->warnings,(int32_t)message);
}
