#pragma once

#include <stdint.h>
#include "building/ModelTypes.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"


typedef struct HouseEconomyContext {
    volatile BuildingRecord *buildings;    /* 0x007999D8 */
    const volatile HouseModel *models;         /* 0x0070CDCC */
    volatile CityRecord *players;   /* 0x00EA1870 */
    const volatile uint32_t *currentPlayer;          /* 0x00EAAC28 */
    const volatile int32_t *foodCount,*foods;        /* 0x00F53DD8/DC */
    const volatile uint32_t *negativeInfluence;      /* 0x00EADCD4 */
} HouseEconomyContext;

uint32_t HouseCheckRequirements(const HouseEconomyContext *,
    int32_t building,uint32_t nextLevel);
void HouseUpdateEvolveText(const HouseEconomyContext *,int32_t building);

/* Complete fixed child of483910; no additional native-entry credit. */
uint32_t HouseMarketSupply(const HouseEconomyContext *,int32_t house,uint32_t market);

int32_t GranaryRemoveResource(volatile BuildingRecord *buildings,
    volatile CityRecord *players,int32_t player,int32_t building,
    int32_t resource,int32_t amount);
int32_t BuildingRecruiterAddInput(volatile BuildingRecord *buildings,
    int32_t building,int32_t amount,int32_t resource);
