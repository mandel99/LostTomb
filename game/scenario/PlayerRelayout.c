#include "scenario/PlayerRelayout.h"
#include <string.h>
#include <stddef.h>

/* Reused CityMigration.c/CityMigrationLayout.h byte-origin transformation.
   Each run copies bytes from the pre-upgrade player layout (which has no
   struct, so its source offsets stay numeric) to a CityRecord field, or
   clears them when the old layout had no such bytes. */
#define AT(field) ((uint32_t)offsetof(CityRecord, field))
enum { Cleared = -1 };
static const struct { uint32_t destination; int32_t oldOffset; uint32_t bytes; }
fields[] = {
    {0, 0x0, 10194},
    {AT(legacyStorageSpace) + 60, Cleared, 12},
    {AT(legacyResourcesStored), 0x27d2, 60},
    {AT(legacyResourcesStored) + 60, Cleared, 12},
    {AT(tradeStatus), 0x280e, 60},
    {AT(tradeStatus) + 60, Cleared, 12},
    {AT(tradeAmountHundreds), 0x284a, 60},
    {AT(tradeAmountHundreds) + 60, Cleared, 12},
    {AT(resourcePermissions), 0x2886, 60},
    {AT(resourcePermissions) + 60, Cleared, 12},
    {AT(reserved8), 0x28fe, 2},
    {AT(legacyGranaryFoodTotals), 0x28c4, 68},
    {AT(legacyWorkshopSpace), 0x2930, 40},
    {AT(foodStoredTotal), 0x2980, 12},
    {AT(reserved9), 0x2978, 272},
    {AT(resourceStockpiled), 0x2a9c, 120},
    {AT(resourceStockpiled) + 120, Cleared, 24},
    {AT(foodMonths), 0x2b14, 4428},
    {AT(workshopStock), 0x3c64, 320},
    {AT(reserved13), 0x3c60, 480},
    {AT(reserved13) + 480, 0x3f80, 860},
    {AT(goldDelivered), Cleared, 4},
    {AT(prosperityTrend), 0x42e0, 440},
    {AT(debtWarningShown), Cleared, 4},
    {AT(cityScoreBase), 0x449c, 40},
    {AT(festivalSquareShows), 0x44c8, 8},
    {AT(countdownActive), 0x44cc, 400},
    {AT(reserved39) + 4, 0x4660, 7},
    {AT(militaryCounts) + 2, 0x4663, 1},
    {AT(militaryCounts) + 3, 0x4668, 4},
    {AT(militaryCounts) + 7, 0x4668, 196},
    {AT(monumentDefinitionIds), 0x4730, 136},
    {AT(reserved46), 0x472c, 92},
    {AT(festivalSquarePlaced), 0x4810, 196},
    {AT(storageSpace) + 120, Cleared, 24},
    {AT(resourcesStored), 0x48d4, 120},
    {AT(resourcesStored) + 120, Cleared, 24},
    {AT(plagueWalkers), 0x494c, 10},
    {AT(reserved49), Cleared, 78}
};
#undef AT

void GameFileRelayoutPlayers(UpgradePlayerRecord players[2])
{
    for (uint32_t player = 0; player < 2; ++player) {
        UpgradePlayerRecord expanded;
        for (uint32_t i = 0; i < sizeof(fields)/sizeof(fields[0]); ++i) {
            if (fields[i].oldOffset == Cleared)
                memset(expanded.bytes + fields[i].destination, 0, fields[i].bytes);
            else
                memcpy(expanded.bytes + fields[i].destination,
                    players[player].bytes + fields[i].oldOffset, fields[i].bytes);
        }
        memcpy(players[player].bytes, expanded.bytes, sizeof(expanded.bytes));
    }
}
