#include "population/CultureMetrics.h"
#include "building/BuildingTypeIds.h"
#include "population/Migration.h"
#include "core/PercentageScale.h"

#include "scenario/PlayerRecord.h"
#include <string.h>
#include "building/BuildingStateIds.h"
#include "religion/GodIds.h"

_Static_assert(sizeof(HealthCoverageBuilding) == 0x108 &&
    offsetof(HealthCoverageBuilding, population) == 0x1c &&
    offsetof(HealthCoverageBuilding, coverage6e) == 0x6e &&
    offsetof(HealthCoverageBuilding, coverage75) == 0x75 &&
    offsetof(HealthCoverageBuilding, coverage76) == 0x76 &&
    offsetof(HealthCoverageBuilding, coverage78) == 0x78,
    "native health coverage building layout");

/* Complete one-callee C translation of Pharaoh.exe 0x004E8630. */
void CityPopulationRequestYearlyUpdate(
    int32_t *playerOneUpdateFlag,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t highestBuildingId,
    HousePopulationPlayerMetrics *currentPlayer)
{
    *playerOneUpdateFlag = 1;
    (void)HousePopulationCalculateTypes(
        buildings, highestBuildingId, currentPlayer);
}

/* Complete C translation of Pharaoh.exe 0x004E7E60. */


void PopulationRebuildYearlyTotals(
    MigrationCity *cities, int32_t player)
{
    MigrationCity *const city = &cities[player];
    int32_t age;
    city->yearlyUpdateRequested = 0;
    city->previousPopulation = city->population;
    city->population = 0;
    for (age = 0; age < 100; ++age)
        city->population += city->peopleAtAge[age];
    if (city->highestPopulation < city->population)
        city->highestPopulation = city->population;
    city->yearlyReset26e4 = 0;
    city->cumulativePopulation += city->population;
    ++city->yearsCounted;
    city->averagePopulation =
        city->cumulativePopulation / city->yearsCounted;
}

enum {
    VenueNone = 0,
    VenueJugglers = 1,
    VenueMusicians = 2,
    VenueDancers = 3,
    VenueSenet = 4,
    VenueZoo = 5,
    FestivalLarge = 2,
    };

enum {
    CultureBuildingLimit = 4000,
    CultureBeerResource = 15
};

static void CultureAdd(int32_t *v, int32_t d)
{
    *v = (int32_t)((uint32_t)*v + (uint32_t)d);
}

/* A venue's show day BYTE (+0xA7..+0xA9) counts a show; without one the
   venue adds its weight to the no-show total. */
static void CultureShow(int32_t counts[2], const BuildingTypeRecord *b,
    int32_t day, int32_t weight)
{
    const uint8_t days = day == 0 ? b->jugglerShowDays :
        day == 1 ? b->musicianShowDays : b->dancerShowDays;
    if (days != 0) CultureAdd(&counts[0], 1);
    else CultureAdd(&counts[1], weight);
}

/* Complete C translation of Pharaoh.exe 0x004550E0. */
void EntertainmentCalculateCulture(
    const EntertainmentCultureContext *c)
{
    ScenarioPlayerRuntime *const p =
        (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;
    const BuildingTypeRecord *const buildings =
        (const BuildingTypeRecord *)(const void *)c->buildings;
    int32_t (*const shows)[2] = p->venueShows;
    int32_t zoo[2];
    int32_t houses = 0, id, most, population;

    p->averageEntertainment = 0;
    memset(p->venueShows, 0, sizeof p->venueShows);
    p->festivalSquareShows = 0;
    p->festivalSquareNoShows = 0;
    p->entertainmentAdviceMode = 0;
    p->averageReligion = 0;
    p->averageEducation = 0;
    p->averageHealth = 0;
    for (id = 1; id < CultureBuildingLimit; ++id) {
        const BuildingTypeRecord *const b = &buildings[id];
        if (b->state != BuildingStateInUse || b->houseSize == 0) continue;
        ++houses;
        CultureAdd(&p->averageEntertainment, b->houseEntertainment);
        CultureAdd(&p->averageReligion, b->houseGodCount);
        CultureAdd(&p->averageEducation, (int8_t)b->houseEducationLevel);
        CultureAdd(&p->averageHealth, (int8_t)b->houseHealthLevel);
    }
    if (houses != 0) {
        p->averageEntertainment /= houses;
        p->averageReligion /= houses;
        p->averageEducation /= houses;
        p->averageHealth /= houses;
    }
    zoo[0] = p->festivalSquareShows;
    zoo[1] = p->festivalSquareNoShows;
    for (id = 1; id < CultureBuildingLimit; ++id) {
        const BuildingTypeRecord *const b = &buildings[id];
        if (b->state != BuildingStateInUse) continue;
        switch (b->buildingType) {
        case Booth:
            CultureShow(shows[0], b, 0, 1);
            break;
        case Bandstand:
            CultureShow(shows[0], b, 0, 2);
            CultureShow(shows[1], b, 1, 2);
            break;
        case Pavilion:
            CultureShow(shows[0], b, 0, 3);
            CultureShow(shows[1], b, 1, 3);
            CultureShow(shows[2], b, 2, 3);
            break;
        case SenetHouse:
            CultureShow(shows[3], b, 0, 100);
            break;
        case Zoo:
            CultureShow(zoo, b, 0, 100);
            break;
        default:
            break;
        }
    }
    p->festivalSquareShows = zoo[0];
    p->festivalSquareNoShows = zoo[1];
    most = 0;
    if (shows[0][1] > most) {
        most = shows[0][1];
        p->entertainmentAdviceMode = VenueJugglers;
    }
    if (shows[1][1] > most) {
        most = shows[1][1];
        p->entertainmentAdviceMode = VenueMusicians;
    }
    if (shows[2][1] > most) {
        most = shows[2][1];
        p->entertainmentAdviceMode = VenueDancers;
    }
    if (shows[3][1] > most) {
        most = shows[3][1];
        p->entertainmentAdviceMode = VenueSenet;
    }
    if (zoo[1] > most)
        p->entertainmentAdviceMode = VenueZoo;
    population = p->population;
    p->festivalSmallCost = population / 20 + 10;
    p->festivalLargeCost = population / 10 + 20;
    p->festivalGrandCost = population / 5 + 40;
    p->festivalGrandBeer = (int32_t)((uint32_t)(population / 500 + 1) * 100u);
    p->festivalGrandUnavailable = 0;
    if ((int32_t)p->resourcesStored[CultureBeerResource] < p->festivalGrandBeer) {
        p->festivalGrandUnavailable = 1;
        if (p->festivalSizeChoice == FestivalGrand)
            p->festivalSizeChoice = FestivalLarge;
    }
}
