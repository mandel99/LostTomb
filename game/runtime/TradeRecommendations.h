#pragma once

#include <stdint.h>

#include "runtime/ModelText.h"

enum {
    TradeRecommendationRows = 4,
    TradeRecommendationColumns = 6,
    TradeModelScratchBytes = 100000
};

typedef struct TradeModelLoadContext {
    const ModelTextLoad *text;
    int32_t (*recommendations)[TradeRecommendationColumns]; /* 0x007758A0 */
    const char *noScreenText;            /* 0x00601BA8 */
    const char *filename;                  /* 0x00601DC0 */
    const char *noFileText;              /* 0x00601D9C */
    const char *rowCountFormat;          /* 0x00601D58 */
    const char *promptCaption;            /* 0x00601D34 */
    const char *loadedText;               /* 0x00601D10 */
} TradeModelLoadContext;

/* Native entry 0x00541310. Loads "trade_recommends.txt" into the spare
   screen and fills the four rows of six recommendations; 0 on failure. */
int32_t TradeRecommendationsLoad(
    const TradeModelLoadContext *context);
