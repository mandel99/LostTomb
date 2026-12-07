#ifndef PHARAOH_RUNTIME_BUILDING_MODEL_LOADING_H
#define PHARAOH_RUNTIME_BUILDING_MODEL_LOADING_H

#include <stdint.h>

#include "pharaoh/building/model_types.h"
#include "pharaoh/runtime/model_difficulty.h"
#include "pharaoh/runtime/model_text.h"

enum {
    PHARAOH_BUILDING_MODEL_EXPECTED_ROWS = 257,
    PHARAOH_BUILDING_MODEL_SCRATCH_BYTES = 100000
};

typedef struct PharaohBuildingModelLoadContext {
    const PharaohModelTextLoad *text;
    const int32_t *difficulty;             /* 0x00E39080 */
    const char *const *filenames;          /* 0x00601908, by difficulty */
    PharaohBuildingModelRecord *building_models; /* 0x00705EA4 */
    PharaohHouseModel *house_models;       /* 0x0070CDCC */
    const char *buildings_key;             /* 0x00601B78 */
    const char *houses_key;                /* 0x00601B08 */
    const char *no_screen_text;            /* 0x00601BA8 */
    const char *no_file_text;              /* 0x00601B88 */
    const char *row_count_format;          /* 0x00601B38 */
    const char *prompt_caption;            /* 0x00601B14 */
    const char *loaded_text;               /* 0x00601AF4 */
} PharaohBuildingModelLoadContext;

/* Native entry 0x00540C90. */
int32_t pharaoh_building_model_load(
    const PharaohBuildingModelLoadContext *context);

#endif
