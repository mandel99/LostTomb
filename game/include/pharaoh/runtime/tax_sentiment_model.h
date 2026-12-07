#ifndef PHARAOH_RUNTIME_TAX_SENTIMENT_MODEL_H
#define PHARAOH_RUNTIME_TAX_SENTIMENT_MODEL_H

#include <stdint.h>

#include "pharaoh/runtime/model_difficulty.h"
#include "pharaoh/runtime/model_text.h"

enum {
    PHARAOH_TAX_MODEL_TAX_PERCENTAGES = 26,
    PHARAOH_TAX_MODEL_INDEX_COUNT = 11,
    PHARAOH_TAX_MODEL_SCRATCH_BYTES = 100000
};

typedef struct PharaohTaxSentimentModel {
    int32_t by_tax_percentage[PHARAOH_TAX_MODEL_TAX_PERCENTAGES]
                             [PHARAOH_TAX_MODEL_INDEX_COUNT];
} PharaohTaxSentimentModel;

typedef struct PharaohTaxSentimentModelLoadContext {
    const PharaohModelTextLoad *text;
    const int32_t *difficulty;             /* 0x00E39080 */
    const char *const *filenames;          /* 0x00601930, by difficulty */
    PharaohTaxSentimentModel *model;       /* 0x00EA1384 */
    const char *no_screen_text;            /* 0x00601BA8 */
    const char *no_file_text;              /* 0x00601C60, the Figure model text */
    const char *row_count_format;          /* 0x00601CC8 */
    const char *prompt_caption;            /* 0x00601CA0 */
    const char *loaded_text;               /* 0x00601C80 */
} PharaohTaxSentimentModelLoadContext;

/* Native entry 0x00541160. */
int32_t pharaoh_tax_sentiment_model_load(
    const PharaohTaxSentimentModelLoadContext *context);

#endif
