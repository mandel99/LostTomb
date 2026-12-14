#pragma once
#include "simulation/FloodCanals.h"
#include "core/CrtRandom.h"
#include "runtime/CrtEhVector.h"
#include "scenario/PlayerRecord.h"
typedef struct FloodSeasonContext {
    FloodWorld *world; /* 0x00D05720 */
    FloodplainSettings *settings; /* world +0x32C40, 0x00D38360 */
    const CityRecord *players; /* 0x00EA1870 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const RandomGeneratorContext *random;
    CrtRandom *crtRandom; /* 0x00604950 */
} FloodSeasonContext;
void FloodplainSettingsBeginSeason(const FloodSeasonContext *c); /* 0x004BD550 */
void FloodsBeginSeason(const FloodSeasonContext *c); /* 0x004BE490 */
void FloodManagerDecreaseNextFloodQuality(const FloodSeasonContext *c); /* 0x004BED00 */
void FloodManagerIncreaseNextFloodQuality(const FloodSeasonContext *c); /* 0x004BED40 */

typedef struct FloodListAdvanceOperations {
    void *userData;
    void (*process)(void *, FloodList *, uint32_t mode, uint32_t percent,
        uint8_t all); /* 0x004BD850 */
} FloodListAdvanceOperations;
void FloodListAdvanceRecedePass(FloodList *list,
    const FloodListAdvanceOperations *o); /* 0x004BE0D0 */

typedef struct FloodWorldInitContext {
    FloodWorld *world; /* 0x00D05720 */
    FloodplainSettings *settings; /* world +0x32C40 */
    const CrtEhVectorHost *vector;
    void *elementContext;
    CrtElementCallback destroy; /* 0x004BD660 (SEH-aware adapter) */
} FloodWorldInitContext;
FloodWorld *FloodWorldConstruct(const FloodWorldInitContext *c); /* 0x004BD2D0 */
FloodWorld *FloodWorldInitializeGlobal(const FloodWorldInitContext *c); /* 0x004BD280 */
