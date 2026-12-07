#ifndef PHARAOH_RUNTIME_TRADE_RECOMMENDATIONS_H
#define PHARAOH_RUNTIME_TRADE_RECOMMENDATIONS_H

#include <stdint.h>

#include "pharaoh/runtime/model_text.h"

enum {
    PHARAOH_TRADE_RECOMMENDATION_ROWS = 4,
    PHARAOH_TRADE_RECOMMENDATION_COLUMNS = 6,
    PHARAOH_TRADE_MODEL_SCRATCH_BYTES = 100000
};

typedef struct PharaohTradeModelLoadContext {
    const PharaohModelTextLoad *text;
    int32_t (*recommendations)[PHARAOH_TRADE_RECOMMENDATION_COLUMNS]; /* 0x007758A0 */
    const char *no_screen_text;            /* 0x00601BA8 */
    const char *filename;                  /* 0x00601DC0 */
    const char *no_file_text;              /* 0x00601D9C */
    const char *row_count_format;          /* 0x00601D58 */
    const char *prompt_caption;            /* 0x00601D34 */
    const char *loaded_text;               /* 0x00601D10 */
} PharaohTradeModelLoadContext;

/* Native entry 0x00541310. Loads "trade_recommends.txt" into the spare
   screen and fills the four rows of six recommendations; 0 on failure. */
int32_t pharaoh_trade_recommendations_load(
    const PharaohTradeModelLoadContext *context);

#endif
