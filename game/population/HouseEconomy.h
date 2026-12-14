#pragma once

#include <stdint.h>
#include "building/ModelTypes.h"
#include "scenario/PlayerRecord.h"

/* Actual7999D8 pool. The market and house inventories overlap. */
typedef struct HouseEconomyRecord {
    uint8_t state,reserved001[2],size,merged,houseSize;
    uint8_t reserved006[0x10-6];
    int16_t type,level;
    uint8_t reserved014[0x1c-0x14];
    int16_t population;
    uint8_t reserved01e[0x35-0x1e],water;
    uint8_t reserved036[6];
    int16_t primaryInput;
    uint8_t reserved03e,well;
    uint8_t reserved040[0x52-0x40];
    uint16_t unsupportedFood;
    union {
        struct { int16_t food[8],beer,pottery,linen,jewelry;
            uint8_t juggler,musician; };
        int16_t marketStock[13]; /* [0] is native market index-1. */
    };
    /* Service coverage, as 0x00453B40 and 0x00454190 read it (0x6E..0x75). */
    uint8_t physician,dancer,courthouse,senet,school,library,reserved074,dentist;
    uint8_t reserved076[0x7e-0x76],mergeState,reserved07f;
    int8_t entertainment,education,health,religion;
    uint8_t reserved084,evolveText,reserved086[0x9e-0x86];
    int16_t potteryDemand,jewelryDemand,linenDemand,beerDemand;
    uint8_t reserved0a6[0xbe-0xa6];
    int8_t desirability;
    uint8_t reserved0bf[0xcc-0xbf];
    int16_t secondaryInput;
    uint8_t reserved0ce[0x104-0xce];
    int16_t primaryOrders,secondaryOrders;
} HouseEconomyRecord;

typedef struct HouseEconomyContext {
    volatile HouseEconomyRecord *buildings;    /* 0x007999D8 */
    const volatile HouseModel *models;         /* 0x0070CDCC */
    volatile ScenarioPlayerRuntime *players;   /* 0x00EA1870 */
    const volatile uint32_t *currentPlayer;          /* 0x00EAAC28 */
    const volatile int32_t *foodCount,*foods;        /* 0x00F53DD8/DC */
    const volatile uint32_t *negativeInfluence;      /* 0x00EADCD4 */
} HouseEconomyContext;

uint32_t HouseCheckRequirements(const HouseEconomyContext *,
    int32_t building,uint32_t nextLevel);
void HouseUpdateEvolveText(const HouseEconomyContext *,int32_t building);

/* Complete fixed child of483910; no additional native-entry credit. */
uint32_t HouseMarketSupply(const HouseEconomyContext *,int32_t house,uint32_t market);

/* OriginEA60AC; actual DWORD resource totals, one49D8 bank per player. */
typedef struct GranaryResourceBank { uint32_t words[sizeof(ScenarioPlayerRuntime)/4]; }
    GranaryResourceBank;
int32_t GranaryRemoveResource(volatile HouseEconomyRecord *buildings,
    volatile GranaryResourceBank *banks,int32_t player,int32_t building,
    int32_t resource,int32_t amount);
int32_t BuildingRecruiterAddInput(volatile HouseEconomyRecord *buildings,
    int32_t building,int32_t amount,int32_t resource);
