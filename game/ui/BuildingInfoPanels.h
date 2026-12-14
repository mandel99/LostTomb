#pragma once
#include <stddef.h>
#include <stdint.h>

enum BuildingInfoCommandKind {
    InfoPanel, InfoTitle, InfoHint,
    InfoInnerPanel, InfoIcon, InfoText,
    InfoNumber, InfoAmount, InfoWalkerPicture,
    InfoOrderRow, InfoInventory, InfoEvolve
};
typedef struct BuildingInfoCommand {
    enum BuildingInfoCommandKind kind;
    int32_t group, text, value, x, y;
} BuildingInfoCommand;
typedef struct InfoBuilding {
    int32_t id,type,subtype,x,y,size,numWorkers,housesCovered,laborCategory;
    int32_t population,populationRoom,taxCoverage,taxIncome,sentiment;
    int32_t sick,sickMonths,evolveText,foodTypes;
    const int32_t *inventory;
} InfoBuilding;
typedef struct InfoWalker {
    int32_t id,type,resourceId,formationId,buildingId;
} InfoWalker;
typedef struct BuildingInfoContext {
    int32_t mode, modeNone, modeTerrain, modeLegion, modeBuilding;
    int32_t modeTransport, modeWarship, rightReleased;
    int32_t focusPrimary, focusSecondary, walkerDrawn;
    int32_t widthBlocks,heightBlocks,selectedWalker,walkerCount;
    const int32_t *walkerIds;
    const InfoBuilding *building;
    const InfoWalker *walkers;
    size_t walkerCapacity;
    int32_t cityPopulation;
    const int32_t *laborAllocated;
    const int32_t *crimeThresholds; size_t crimeThresholdCount;
    int32_t modelLaborers, sickDisease, sickFrogs;
    int32_t closestRoad;
    int32_t (*handleWindowButtons)(void *);
    void (*handleRightClick)(void *);
    void (*handleWalkerList)(void *);
    void (*handleBuildingButtons)(void *);
    void (*drawTerrainForeground)(void *);
    void (*drawLegionForeground)(void *);
    void (*drawBuildingForeground)(void *);
    void (*buttonRow)(void *,int32_t,int32_t *);
    void (*drawWalkerClass)(void *,const InfoWalker *);
    void (*drawHouseInventory)(void *,const InfoBuilding *);
    void (*drawHouseEvolve)(void *,const InfoBuilding *);
    void (*emit)(void *,const BuildingInfoCommand *);
    void *userData;
} BuildingInfoContext;

typedef struct TradeCity {
    uint8_t inUse,trading,sellsLuxury,hasLimit;
    int32_t luxurySlot;
} TradeCity;
typedef struct HouseTradeContext {
    const TradeCity *cities; size_t cityCount;
    int32_t canProduceGems, luxuryIndustryCount, importsLuxury;
} HouseTradeContext;

void BuildingInfoDrawForeground(BuildingInfoContext *);
void BuildingInfoHandleInput(BuildingInfoContext *);
void BuildingInfoDrawNoInfo(BuildingInfoContext *);
void BuildingInfoDrawWalkerList(BuildingInfoContext *);
void BuildingInfoDrawWalkerInfo(BuildingInfoContext *,int32_t);
void HouseDrawPopulation(BuildingInfoContext *,int32_t);
void HouseDrawTaxes(BuildingInfoContext *,int32_t);
void HouseDrawCrime(BuildingInfoContext *,int32_t);
void HouseDrawVacantLot(BuildingInfoContext *);
void BuildingDrawFarmWorkers(BuildingInfoContext *,int32_t,int32_t);
void BuildingDrawEmployment(BuildingInfoContext *,int32_t,int32_t);
int32_t HouseTradeGoods(const HouseTradeContext *,int32_t *,int32_t);
void HouseDraw(BuildingInfoContext *);
