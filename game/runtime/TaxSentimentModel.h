#pragma once

#include <stdint.h>

#include "runtime/ModelDifficulty.h"
#include "runtime/ModelText.h"

enum {
    TaxModelTaxPercentages = 26,
    TaxModelIndexCount = 11,
    TaxModelScratchBytes = 100000
};

typedef struct TaxSentimentModel {
    int32_t byTaxPercentage[TaxModelTaxPercentages]
                             [TaxModelIndexCount];
} TaxSentimentModel;

typedef struct TaxSentimentModelLoadContext {
    const ModelTextLoad *text;
    const int32_t *difficulty;             /* 0x00E39080 */
    const char *const *filenames;          /* 0x00601930, by difficulty */
    TaxSentimentModel *model;       /* 0x00EA1384 */
    const char *noScreenText;            /* 0x00601BA8 */
    const char *noFileText;              /* 0x00601C60, the Figure model text */
    const char *rowCountFormat;          /* 0x00601CC8 */
    const char *promptCaption;            /* 0x00601CA0 */
    const char *loadedText;               /* 0x00601C80 */
} TaxSentimentModelLoadContext;

/* Native entry 0x00541160. */
int32_t TaxSentimentModelLoad(
    const TaxSentimentModelLoadContext *context);
