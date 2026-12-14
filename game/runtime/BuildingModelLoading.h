#pragma once

#include <stdint.h>

#include "building/ModelTypes.h"
#include "runtime/ModelDifficulty.h"
#include "runtime/ModelText.h"

enum {
    BuildingModelExpectedRows = 257,
    BuildingModelScratchBytes = 100000
};

typedef struct BuildingModelLoadContext {
    const ModelTextLoad *text;
    const int32_t *difficulty;             /* 0x00E39080 */
    const char *const *filenames;          /* 0x00601908, by difficulty */
    BuildingModelRecord *buildingModels; /* 0x00705EA4 */
    HouseModel *houseModels;       /* 0x0070CDCC */
    const char *buildingsKey;             /* 0x00601B78 */
    const char *housesKey;                /* 0x00601B08 */
    const char *noScreenText;            /* 0x00601BA8 */
    const char *noFileText;              /* 0x00601B88 */
    const char *rowCountFormat;          /* 0x00601B38 */
    const char *promptCaption;            /* 0x00601B14 */
    const char *loadedText;               /* 0x00601AF4 */
} BuildingModelLoadContext;

/* Native entry 0x00540C90. */
int32_t BuildingModelLoad(
    const BuildingModelLoadContext *context);
