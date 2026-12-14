#pragma once
#include <stdint.h>
#include <stddef.h>
#include "building/TypeQueries.h"
#include "simulation/CultureRatings.h"
#include "core/DynamicQueueGrowth.h"
#include "runtime/TextLoading.h"
#include "scenario/ScenarioInitCustom.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"

typedef struct BuildingKingdomBindings {
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const BuildingRecord *types; /* 0x007999D8 */
    int32_t *kingdomRating; /* 0x00EA5B48 + player*0x49D8 */
} BuildingKingdomBindings;
typedef struct WalkerQueueBindings {
    const BuildingRecord *buildings; /* 0x007999D8 */
    const WalkerRecord *walkers; /* 0x00BCD5F8, stride 0x184, action byte at 0x38 */
    DynamicQueueSlot *queues; /* 0x009783A4 */
    const HistoryMemory *memory; /* [scratch] only the queue push receives it */
} WalkerQueueBindings;
typedef struct BuildingCaptionBindings {
    const BuildingRecord *buildings; /* 0x007999D8, stride 0x108 */
    TextSelection *text; /* 0x00E20764 */
} BuildingCaptionBindings;
typedef struct BuildingFileBindings {
    const char *mode; /* 0x0057C280 */
    void *(*open)(const char *,const char *); /* 0x00561A0A */
    uint32_t (*transfer)(void *,uint32_t,uint32_t,void *); /* 0x00561F5F */
    int32_t (*close)(void *); /* 0x00561994 */
} BuildingFileBindings;

/* 0x004C5300 */
void BuildingUpdateKingdomGroup(const BuildingKingdomBindings *c);
/* 0x004A4340 */
uint8_t WalkerEnqueueForBuilding(const WalkerQueueBindings *c,int32_t walkerId,int32_t buildingId);
/* 0x004CA6D0 */
void BuildingSelectValueCaption(const BuildingCaptionBindings *c,int32_t buildingId);
/* 0x004C58D0 */
uint8_t BuildingFileTransferRecord(const BuildingFileBindings *c,void *record,const char *path);
