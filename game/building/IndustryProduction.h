#pragma once

#include <stdint.h>
#include "building/ModelTypes.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"

typedef struct IndustryProductionOperations {
    void *userData;
    void (*prepareFarms)(void *);                                   /* 0x00488630 on 0x00BCA350 */
    uint8_t (*isFloodplainFarm)(void *, int32_t building);         /* 0x00488050 AL */
    uint32_t (*resourceBlocked)(void *, int32_t building);          /* 0x00459240 */
    uint8_t (*productionPaused)(void *, int32_t building);          /* 0x00488350 AL */
    int32_t (*godGroup)(void *, int32_t god);                       /* 0x004C5120 */
    uint8_t (*templeUpgradePresent)(void *, int32_t god, int32_t level); /* 0x004C52D0 AL */
    uint8_t (*isFarm)(void *, int32_t building);                    /* 0x00488030 AL */
} IndustryProductionOperations;

typedef struct IndustryProductionContext {
    BuildingRecord *buildings;                  /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding;     /* 0x0078D790 */
    const BuildingModelRecord *buildingModels; /* 0x00705EA4 */
    const CityRecord *players;              /* 0x00EA1870 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
} IndustryProductionContext;

/* Complete typed C translation of Pharaoh.exe 0x00455900: advances the
   production progress (WORD +0x54) of working industries by their workers
   (+0x40), with a half bonus from the festival god of group 2 (some types
   also need its temple upgrade), capped at 200 (400 with raw input) except
   for farms; floodplain farms take their model workforce while permitted.
   Inactive type 0xB1 still progresses up to 400. */
void IndustryProductionUpdate(const IndustryProductionContext *c,
    const IndustryProductionOperations *o);
