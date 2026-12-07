#ifndef PHARAOH_RUNTIME_FIGURE_MODEL_LOADING_H
#define PHARAOH_RUNTIME_FIGURE_MODEL_LOADING_H

#include <stdint.h>

#include "pharaoh/runtime/model_difficulty.h"
#include "pharaoh/runtime/model_text.h"
#include "pharaoh/walker/model_types.h"

enum {
    PHARAOH_FIGURE_MODEL_EXPECTED_ROWS =
        PHARAOH_FIGURE_MODEL_RECORD_COUNT +
        PHARAOH_ENEMY_MODEL_NATION_COUNT * PHARAOH_ENEMY_MODEL_TYPE_COUNT,
    PHARAOH_FIGURE_MODEL_SCRATCH_BYTES = 100000
};

typedef struct PharaohFigureModelLoadContext {
    const PharaohModelTextLoad *text;
    const int32_t *difficulty;             /* 0x00E39080 */
    const char *const *filenames;          /* 0x0060191C, by difficulty */
    PharaohFigureModelTable *figure_models; /* 0x007090CC */
    PharaohEnemyModelTable *enemy_models;  /* 0x007083AC */
    const char *figures_key;               /* 0x00601C54 */
    const char *enemies_key;               /* 0x00601BE8 */
    const char *no_screen_text;            /* 0x00601BA8 */
    const char *no_file_text;              /* 0x00601C60 */
    const char *row_count_format;          /* 0x00601C14 */
    const char *prompt_caption;            /* 0x00601BF4 */
    const char *loaded_text;               /* 0x00601BC8 */
} PharaohFigureModelLoadContext;

/* Native entry 0x00540ED0. */
int32_t pharaoh_figure_model_load(const PharaohFigureModelLoadContext *context);

#endif
