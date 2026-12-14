#pragma once
#include "monuments/PyramidConstruction.h"
#include "monuments/Stages.h"
typedef struct PyramidLevelWaitLiveState {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *gridStart; /* 0x00BCA2D8 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const uint32_t *pyramidStyle; /* 0x005E4EF4 */
    const PyramidSpecialStageTable *regularTables; /* 0x005F6CD0 */
    const PyramidSpecialStageTable *styleFiveTables; /* 0x005F6D58 */
    PyramidConstructionContext *construction;
} PyramidLevelWaitLiveState;
uint8_t PyramidLevelWaitLive(PyramidLevelWaitLiveState *c,int32_t walkerId); /* 0x004F4440 */
