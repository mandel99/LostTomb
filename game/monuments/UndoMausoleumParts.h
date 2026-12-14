#pragma once
#include <stdint.h>
#include <stddef.h>
#include "ui/CityUndoLive.h"

typedef struct MausoleumUndoPartsBindings {
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint8_t *partDefinitions; /* 0x005E2AE4, stride 0x34 */
    MausoleumImageContext *images;
} MausoleumUndoPartsBindings;

/* 0x004DF2C0 */
void CityUndoResetMausoleumParts(const MausoleumUndoPartsBindings *c,int32_t building);
