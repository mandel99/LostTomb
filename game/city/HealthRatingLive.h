#pragma once
#include <stddef.h>
#include "building/HouseHealth.h"
#include "simulation/Disease.h"
#include "religion/GodEffects.h"
typedef struct HealthPlayerLive {
    uint8_t reserved00[0x14];
    int32_t targetHealth,health;
    uint8_t reserved1c[8];
    int32_t population;
    uint8_t reserved28[0x4478-0x28];
    int16_t templeEnabled;
    uint8_t reserved447a[0x472c-0x447a];
    int32_t templeId;
    uint8_t reserved4730[0x4750-0x4730];
    int32_t plagueHouseCount;
    uint8_t reserved4754[0x49d8-0x4754];
} HealthPlayerLive;
_Static_assert(sizeof(HealthPlayerLive)==0x49d8 && offsetof(HealthPlayerLive,plagueHouseCount)==0x4750 && offsetof(HealthPlayerLive,templeId)==0x472c,"native player layout");
typedef struct HealthRatingLive {
    HealthPlayerLive *players; /* 0x00EA1870 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    const int8_t *robberWarning; /* 0x00E38EA8 */
    const int32_t *scenarioPenalty; /* 0x00E38EBC */
    uint8_t *recalculate; /* 0x00EAAC2C */
    const int32_t (*populationBonus)[2]; /* 0x005E4B8C, 10 pairs, writable native table */
    HouseHealthContext *house;
    DiseaseUpdateContext *disease;
    GodEffectContext *gods;
    RandomGeneratorContext *random;
    void *user;
    void (*postMessage)(void *,int32_t,int32_t,int32_t); /* 0x004E2970 */
    /* Preserve native IDIV exception if percentage status is overflow. */
    void (*divideFault)(void *);
} HealthRatingLive;
void CityHealthUpdateRatingLive(HealthRatingLive *c); /* 004E81D0 */
