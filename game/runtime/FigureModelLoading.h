#pragma once

#include <stdint.h>

#include "runtime/ModelDifficulty.h"
#include "runtime/ModelText.h"
#include "walker/ModelTypes.h"

enum {
    FigureModelExpectedRows =
        FigureModelRecordCount +
        EnemyModelNationCount * EnemyModelTypeCount,
    FigureModelScratchBytes = 100000
};

typedef struct FigureModelLoadContext {
    const ModelTextLoad *text;
    const int32_t *difficulty;             /* 0x00E39080 */
    const char *const *filenames;          /* 0x0060191C, by difficulty */
    FigureModelTable *figureModels; /* 0x007090CC */
    EnemyModelTable *enemyModels;  /* 0x007083AC */
    const char *figuresKey;               /* 0x00601C54 */
    const char *enemiesKey;               /* 0x00601BE8 */
    const char *noScreenText;            /* 0x00601BA8 */
    const char *noFileText;              /* 0x00601C60 */
    const char *rowCountFormat;          /* 0x00601C14 */
    const char *promptCaption;            /* 0x00601BF4 */
    const char *loadedText;               /* 0x00601BC8 */
} FigureModelLoadContext;

/* Native entry 0x00540ED0. */
int32_t FigureModelLoad(const FigureModelLoadContext *context);
