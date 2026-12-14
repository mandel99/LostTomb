#pragma once

#include <stddef.h>
#include <stdint.h>
#include "building/TypeQueries.h"
#include "population/HealthCoverage.h"

struct MigrationCity;

/* Native 0x004E87A0 (player): rebuilds the player's yearly population
   totals in the shared city bank. */
void PopulationRebuildYearlyTotals(
    struct MigrationCity *cities, int32_t player);
void CityPopulationRequestYearlyUpdate(
    int32_t *playerOneUpdateFlag,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t highestBuildingId,
    HousePopulationPlayerMetrics *currentPlayer);


/* The current player's culture DWORDs: averages +0x4384/+0x4518..+0x4520,
   venue shows +0x4360..+0x437C and +0x44C8/+0x44CC, the venue needing
   shows +0x4380 and the festival costs +0x4504..+0x4514. */
typedef struct EntertainmentCultureContext {
    const uint8_t *buildings;        /* 0x007999D8, stride 0x108 */
    uint8_t *players;                /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *currentPlayer;  /* 0x00EAAC28 */
} EntertainmentCultureContext;

/* Native 0x004550E0. */
void EntertainmentCalculateCulture(
    const EntertainmentCultureContext *c);
