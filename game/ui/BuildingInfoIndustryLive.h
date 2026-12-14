#pragma once

#include "ui/BuildingInfoContentLive.h"
#include "simulation/IndustryQueries.h"
#include "rendering/OverlayMetrics.h"
#include "map/HouseWater.h"
#include "population/FoodSupplyQuery.h"
#include "scenario/ScenarioInitCustom.h"

typedef struct InfoIndustryLiveContext {
    const InfoContentDrawContext *content;
    const FoodSupplyQueryContext *food;
    const MapHouseWaterContext *houseWater;
    const ScenarioPlayerRuntime *players;
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *farmProgressMax; /* 0x00BCA34C */
    const int32_t *month,*floodSeasonMonth; /* 0x0078D7C0/D386D0 */
    /* Actual56F5B8 schedule. Backing includes the four preceding DWORDs:
     * the Native non-farm/default crop -1 reads them without a guard. */
    const int32_t *harvestMonths; /* 0x0056F5B8 */
    const char *percentSuffix; /* 0x005E03FC, percent sign and NUL */
} InfoIndustryLiveContext;

/* Full real drawing providers. All nested contexts borrow the same actual
 * 224-byte info state,264-byte building pool, city/map and text/image state.
 * textWidth aliases text.drawing.cursorX; actual fonts and framebuffer are
 * supplied by the existing StorageInfoDrawContext. No command emitters. */
void InfoIndustryDrawWaterLift(const InfoIndustryLiveContext *);
void InfoIndustryDrawWaterSupply(const InfoIndustryLiveContext *);
void InfoIndustryDrawWell(const InfoIndustryLiveContext *);
void InfoIndustryDrawWorkCamp(const InfoIndustryLiveContext *);
void InfoIndustryDrawFarmCrop(const InfoIndustryLiveContext *,int32_t group);
void InfoIndustryDrawBarleyFarm(const InfoIndustryLiveContext *);
void InfoIndustryDrawGrainFarm(const InfoIndustryLiveContext *);
void InfoIndustryDrawLettuceFarm(const InfoIndustryLiveContext *);
void InfoIndustryDrawFlaxFarm(const InfoIndustryLiveContext *);
void InfoIndustryDrawHennaFarm(const InfoIndustryLiveContext *);
void InfoIndustryDrawReedGatherer(const InfoIndustryLiveContext *);
void InfoIndustryDrawCattleRanch(const InfoIndustryLiveContext *);
void InfoIndustryDrawStoneQuarry(const InfoIndustryLiveContext *);
void InfoIndustryDrawGoldMine(const InfoIndustryLiveContext *);
void InfoIndustryDrawCopperMine(const InfoIndustryLiveContext *);
void InfoIndustryDrawGemstoneMine(const InfoIndustryLiveContext *);
void InfoIndustryDrawClayPit(const InfoIndustryLiveContext *);
void InfoIndustryDrawBrewery(const InfoIndustryLiveContext *);
void InfoIndustryDrawWeaver(const InfoIndustryLiveContext *);
void InfoIndustryDrawWeaponsmith(const InfoIndustryLiveContext *);
void InfoIndustryDrawCarpentersGuild(const InfoIndustryLiveContext *);
void InfoIndustryDrawBricklayersGuild(const InfoIndustryLiveContext *);
void InfoIndustryDrawStonemasonsGuild(const InfoIndustryLiveContext *);
void InfoIndustryDrawArtisansGuild(const InfoIndustryLiveContext *);
void InfoIndustryDrawHuntingLodge(const InfoIndustryLiveContext *);

/* Bind the already complete489240/508E00 IndustryQueries.c algorithms to
 * genuine current C queries and the complete raw-producer renderer below.
 * These adapters introduce no replacement Native query owners. */
IndustryQueryContext InfoIndustryQueryContext(const InfoIndustryLiveContext *);
void InfoIndustryDrawQuarry(const InfoIndustryLiveContext *,int32_t resource);
void InfoIndustryDrawRawProducer(const InfoIndustryLiveContext *,
    int32_t help,int32_t resource,int32_t group,int32_t showsStock);

/* Shared whole C algorithms; linkage adoption adds no Native owner. */
void InfoIndustryDrawFarm(const InfoIndustryLiveContext *,
    int32_t help,int32_t resource,int32_t group);
void InfoIndustryDrawWorkshop(const InfoIndustryLiveContext *,
    int32_t help,int32_t product,int32_t group,int32_t raw,int32_t raw2,int32_t haltResource);
