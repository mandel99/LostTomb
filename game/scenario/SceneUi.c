#include "scenario/SceneUi.h"
#include "core/X87Numeric.h"
#include "core/PercentageScale.h"
#include "population/AgeCounts.h"
#include "religion/BuildingTypes.h"
#include "building/BuildingTypeIds.h"
#include "religion/GodIds.h"

_Static_assert(offsetof(ScenarioPlayerRuntime, schoolAgePopulation)==0x2c &&
    offsetof(ScenarioPlayerRuntime, academyAgePopulation)==0x30 &&
    offsetof(ScenarioPlayerRuntime, templeComplexEnabled)==0x4478 &&
    offsetof(ScenarioPlayerRuntime, templeComplexBuildingId)==0x472c,
    "native loaded scene UI fields");

static int32_t Percentage(uint32_t amount, int32_t population)
{
    const int32_t value = ScaleValueToPercent((int32_t)amount, population).value;
    return value > 100 ? 100 : value;
}

/* Native00468170; count arithmetic wraps before the signed percentage call. */
void CityUpdateServiceCoverage(SceneUi *c)
{
    static const uint8_t types[5] = {Booth,Bandstand,Pavilion,SenetHouse,Zoo};
    static const uint32_t capacity[5] = {400,700,1200,5000,7500};
    ScenarioPlayerRuntime *p = &c->players[*c->currentPlayer];
    CityServiceCoverage *out = c->coverage;
    const uint32_t *active = c->activeBuildings;
    uint32_t sum = 0;
    int32_t godCount = 0;
    for (int32_t i = 0; i < 5; ++i)
        out->entertainment[i] = Percentage(active[types[i]] * capacity[i], p->population);
    for (int32_t i = 0; i < 5; ++i) {
        if (c->godStatus[i] == GodStatusLocal || c->godStatus[i] == GodStatusPatron) {
            const uint32_t complex = active[ReligionBuildingTypeForGod(
                i, GodBuildingTempleComplex)];
            const uint32_t temple = active[ReligionBuildingTypeForGod(
                i, GodBuildingTemple)];
            const uint32_t shrine = active[ReligionBuildingTypeForGod(
                i, GodBuildingShrine)];
            const uint32_t weight = c->godStatus[i] == 2 ? 1u : 2u;
            out->gods[i] = Percentage(complex * 8000u + temple * (375u * weight) +
                shrine * (150u * weight), p->population);
            ++godCount;
        } else out->gods[i] = 0;
        sum += (uint32_t)out->gods[i];
    }
    /* Possible original bug: no active gods produces x87 0/0. Keep its
     * masked result and status flags, rather than substituting integer zero. */
    out->religion = X87IntegerRatio((int32_t)sum, godCount);
    p->schoolAgePopulation = PopulationCountSchoolAge(c->peopleAtAge);
    p->academyAgePopulation = PopulationCountAcademyAge(c->peopleAtAge);
    out->school = Percentage(active[51] * 300u, p->schoolAgePopulation);
    out->academy = Percentage(active[53] * 800u, p->population);
    CityCultureUpdateHealthCoverage(c->healthBuildings,
        BuildingRecordCount, &out->health76, &out->health78,
        &out->health6e, &out->health75);
}

static void Coverage(void *p) {CityUpdateServiceCoverage(p);}
static void Menu(void *p) {BuildMenuUpdate(((SceneUi *)p)->buildMenu);}
static void Sidebar(void *p) {SidebarUpdateBuildButtons(((SceneUi *)p)->buildMenu);}

void SavedGameBindUiSteps(
    SavedGameInitializeOperations *ops, SceneUi *c)
{
    ops->step[InitCultureCoverage] = (SavedGameStepBinding){c, Coverage};
    ops->step[InitBuildingMenu] = (SavedGameStepBinding){c, Menu};
    ops->step[InitSidebar] = (SavedGameStepBinding){c, Sidebar};
}
