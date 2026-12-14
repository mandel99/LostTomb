#pragma once

#include <stdint.h>

typedef struct BuildingTypeRecord BuildingTypeRecord;
typedef struct WorkshopInputState WorkshopInputState;
typedef struct CrtRandom CrtRandom;

typedef enum GodBuildingKind {
    GodBuildingTemple = 0,
    GodBuildingTempleComplex = 1,
    GodBuildingShrine = 2
} GodBuildingKind;

typedef struct GodState {
    uint8_t targetMood[5];
    uint8_t mood[5];
    uint8_t wrathBolts[5];
    uint8_t happyBolts[5];
    uint8_t extraState1[5];
    uint8_t extraState2[5];
    uint8_t extraState3[5];
    int32_t monthsSinceFestival[5];
    int16_t raTradeBonusMonths;
    int16_t raTradePenaltyMonths;
    int16_t raTradeMinorPenaltyMonths;
    int32_t raExportsBonusMonths;
    int32_t raNoTradersMonths;
    int32_t godsAngryMessageDelay;
} GodState;

/* Original address 0x004C06E0. */
int32_t ReligionBuildingTypeForGod(
    int32_t god, GodBuildingKind kind);
void CityGodsInit(GodState *state);
int32_t CityGodWithStatus(
    const int16_t statuses[5], int32_t status);
uint32_t CityGodsSelectAngriest(
    const int16_t active[5], const int8_t wrath[5], const int8_t mood[5],
    int32_t *selectedGod);
int32_t CityGodsCompareHouseLevels(
    const BuildingTypeRecord *buildings,
    const int32_t *firstBuildingId,
    const int32_t *secondBuildingId);
int32_t PtahMinorBlessing(
    BuildingTypeRecord *buildings,
    const int32_t *buildingCountTotal,
    const int32_t *buildingCountIndustryActive,
    CrtRandom *random,
    WorkshopInputState *workshopState);
