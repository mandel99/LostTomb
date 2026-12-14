#pragma once

#include <stdbool.h>
#include <stdint.h>

enum IndustryPanelId {
    PanelBarleyFarm,
    PanelGrainFarm,
    PanelLettuceFarm,
    PanelFlaxFarm,
    PanelHennaFarm,
    PanelStoneQuarry,
    PanelGoldMine,
    PanelCopperMine,
    PanelGemstoneMine,
    PanelClayPit,
    PanelBrewery,
    PanelWeaver,
    PanelWeaponsmith,
    PanelCarpentersGuild,
    PanelBricklayersGuild,
    PanelStonemasonsGuild,
    PanelCount
};

enum IndustryCommandKind {
    IndustrySetHelp,
    IndustryTitle,
    IndustryTitleIcon,
    IndustryProduction,
    IndustryLine,
    IndustryNumber,
    IndustryStock,
    IndustryText,
    IndustryNoRoad,
    IndustryWorkersPanel,
    IndustryInnerPanel,
    IndustryEmployment,
    IndustryFarmWorkers,
    IndustryDescription
};

typedef struct IndustryBuilding {
    int32_t numWorkers;
    int32_t loadsStored;
    int32_t secondInputStock;
    int32_t progress;
    int32_t curseDaysLeft;
    int32_t workerCount;
    int32_t laborDaysLeft[2];
} IndustryBuilding;

typedef struct IndustryPanelSpec {
    int32_t help;
    int32_t product;
    int32_t group;
    int32_t rawResource;
    int32_t secondRawResource;
    int32_t haltResource;
    int32_t showsStock;
    int32_t noRawText;
} IndustryPanelSpec;

typedef struct IndustryCommand {
    enum IndustryCommandKind kind;
    int32_t group;
    int32_t text;
    int32_t resource;
    int32_t value;
    int32_t x;
    int32_t y;
} IndustryCommand;

typedef void (*IndustryEmitFunction)(
    void *userData, const IndustryCommand *command);
typedef int32_t (*IndustryValueFunction)(void *userData);
typedef int32_t (*IndustryTextFunction)(void *userData,
    int32_t baseText);
typedef bool (*IndustryPredicateFunction)(void *userData);

typedef struct IndustryPanelContext {
    const IndustryBuilding *building;
    const IndustryPanelSpec *specs;
    const uint8_t *mothballed;
    int32_t noResource;
    int32_t roadAccess;
    int32_t panelY;
    int32_t panelHeightBlocks;
    int32_t blockHeight;
    int32_t farmGroup;
    int32_t monthsGroup;
    int32_t resourceNamesGroup;
    int32_t workCampHelp;
    int32_t workCampGroup;
    int32_t reedHelp;
    int32_t reedGroup;
    int32_t reedResource;
    int32_t cattleHelp;
    int32_t cattleGroup;
    int32_t cattleProduct;
    int32_t cattleRawResource;
    int32_t artisansHelp;
    int32_t artisansGroup;
    int32_t paintResource;
    int32_t clayResource;
    int32_t huntingHelp;
    int32_t huntingGroup;
    int32_t gameMeatResource;
    IndustryValueFunction farmGrowthPercent;
    IndustryValueFunction farmFertility;
    IndustryValueFunction nextHarvestMonth;
    IndustryPredicateFunction farmOnFloodplain;
    IndustryPredicateFunction buildingIsCropFarm;
    IndustryPredicateFunction farmHasWater;
    IndustryTextFunction workerPercentageText;
    IndustryEmitFunction emit;
    void *userData;
} IndustryPanelContext;

void IndustryDrawWorkCamp(IndustryPanelContext *context);
void IndustryDrawFarmCrop(IndustryPanelContext *context,
    int32_t group);
void IndustryDrawBarleyFarm(IndustryPanelContext *context);
void IndustryDrawGrainFarm(IndustryPanelContext *context);
void IndustryDrawLettuceFarm(IndustryPanelContext *context);
void IndustryDrawFlaxFarm(IndustryPanelContext *context);
void IndustryDrawHennaFarm(IndustryPanelContext *context);
void IndustryDrawReedGatherer(IndustryPanelContext *context);
void IndustryDrawCattleRanch(IndustryPanelContext *context);
void IndustryDrawStoneQuarry(IndustryPanelContext *context);
void IndustryDrawGoldMine(IndustryPanelContext *context);
void IndustryDrawCopperMine(IndustryPanelContext *context);
void IndustryDrawGemstoneMine(IndustryPanelContext *context);
void IndustryDrawClayPit(IndustryPanelContext *context);
void IndustryDrawBrewery(IndustryPanelContext *context);
void IndustryDrawWeaver(IndustryPanelContext *context);
void IndustryDrawWeaponsmith(IndustryPanelContext *context);
void IndustryDrawCarpentersGuild(IndustryPanelContext *context);
void IndustryDrawBricklayersGuild(IndustryPanelContext *context);
void IndustryDrawStonemasonsGuild(IndustryPanelContext *context);
void IndustryDrawArtisansGuild(IndustryPanelContext *context);
void IndustryDrawHuntingLodge(IndustryPanelContext *context);
