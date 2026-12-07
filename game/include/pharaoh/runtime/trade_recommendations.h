#ifndef PHARAOH_RUNTIME_TRADE_RECOMMENDATIONS_H
#define PHARAOH_RUNTIME_TRADE_RECOMMENDATIONS_H

#include <stdint.h>

#include "pharaoh/runtime/model_text.h"

enum {
    PHARAOH_TRADE_RECOMMENDATION_ROWS = 4,
    PHARAOH_TRADE_RECOMMENDATION_COLUMNS = 6,
    PHARAOH_TRADE_MODEL_SCRATCH_BYTES = 100000
};

typedef struct PharaohTradeModelOperations {
    void *user_data;
    void (*log)(void *user_data, const char *text); /* 0x004CE6E0 (text, 0, 0) */
    int32_t (*load_file)(void *user_data, const char *filename,
        uint8_t *destination, int32_t mode);         /* 0x004CEB60 */
    int32_t (*file_size)(void *user_data, const char *filename); /* 0x004CED50 */
    int32_t (*message_box)(void *user_data, void *window, const char *text,
        const char *caption, uint32_t type);         /* IAT 0x0056F1DC */
} PharaohTradeModelOperations;

typedef struct PharaohTradeModelLoadContext {
    uint8_t *const *spare_screen;          /* 0x00E92E1C */
    void *const *window;                   /* 0x00E39140 */
    int32_t (*recommendations)[PHARAOH_TRADE_RECOMMENDATION_COLUMNS]; /* 0x007758A0 */
    const uint8_t *decimal_tail;           /* 0x005E05AC */
    const char *no_screen_text;            /* 0x00601BA8 */
    const char *filename;                  /* 0x00601DC0 */
    const char *no_file_text;              /* 0x00601D9C */
    const char *row_count_format;          /* 0x00601D58 */
    const char *prompt_format;             /* 0x005DA204 */
    const char *prompt_caption;            /* 0x00601D34 */
    const char *loaded_text;               /* 0x00601D10 */
    const PharaohTradeModelOperations *operations;
} PharaohTradeModelLoadContext;

/* Native entry 0x00541310. Loads "trade_recommends.txt" into the spare
   screen and fills the four rows of six recommendations; 0 on failure. */
int32_t pharaoh_trade_recommendations_load(
    const PharaohTradeModelLoadContext *context);

#endif
