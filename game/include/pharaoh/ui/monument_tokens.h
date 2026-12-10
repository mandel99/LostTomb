#ifndef PHARAOH_UI_MONUMENT_TOKENS_H
#define PHARAOH_UI_MONUMENT_TOKENS_H

#include "pharaoh/ui/message_tokens.h"

#include <stdint.h>

enum PharaohMonumentBuildingType {
    PHARAOH_MONUMENT_PYRAMID = 183,
    PHARAOH_MONUMENT_SMALL_OBELISK = 207,
    PHARAOH_MONUMENT_LARGE_OBELISK = 208,
    PHARAOH_MONUMENT_SPHINX = 210,
    PHARAOH_MONUMENT_SUN_TEMPLE = 213,
    PHARAOH_MONUMENT_MAUSOLEUM = 222,
    PHARAOH_MONUMENT_ALEXANDRIA_LIBRARY = 225,
    PHARAOH_MONUMENT_CAESAREUM = 227,
    PHARAOH_MONUMENT_LIGHTHOUSE = 228,
    PHARAOH_MONUMENT_SMALL_ROYAL_TOMB = 229,
    PHARAOH_MONUMENT_ABU_SIMBEL = 230,
    PHARAOH_MONUMENT_MEDIUM_ROYAL_TOMB = 234,
    PHARAOH_MONUMENT_LARGE_ROYAL_TOMB = 235,
    PHARAOH_MONUMENT_GRAND_ROYAL_TOMB = 236
};

enum PharaohMonumentResource {
    PHARAOH_MONUMENT_RESOURCE_BRICKS = 12,
    PHARAOH_MONUMENT_RESOURCE_GRANITE = 26,
    PHARAOH_MONUMENT_RESOURCE_COPPER = 29
};

enum PharaohMonumentPhraseBufferIndex {
    PHARAOH_MONUMENT_BUFFER_TOTAL_SECONDARY,
    PHARAOH_MONUMENT_BUFFER_TOTAL_MAIN,
    PHARAOH_MONUMENT_BUFFER_LOADS_REMAINDER_SECONDARY,
    PHARAOH_MONUMENT_BUFFER_LOADS_REMAINDER_MAIN,
    PHARAOH_MONUMENT_BUFFER_LOADS_CURRENT_SECONDARY,
    PHARAOH_MONUMENT_BUFFER_LOADS_CURRENT_MAIN,
    PHARAOH_MONUMENT_BUFFER_NEEDED_REMAINDER_SECONDARY,
    PHARAOH_MONUMENT_BUFFER_NEEDED_REMAINDER_MAIN,
    PHARAOH_MONUMENT_BUFFER_NEEDED_CURRENT_SECONDARY,
    PHARAOH_MONUMENT_BUFFER_NEEDED_CURRENT_MAIN,
    PHARAOH_MONUMENT_BUFFER_COUNT
};

/* Cells of the native pyramid progress report (the info init reports). */
typedef struct PharaohPyramidProgress {
    int32_t height;            /* 0x00EADC4C */
    int32_t frontier_main;     /* 0x00EADC60 */
    int32_t frontier_casing;   /* 0x00EADC64 */
    int32_t main_remaining;    /* 0x00EADC68 */
    int32_t casing_remaining;  /* 0x00EADC6C */
    int32_t main_total;        /* 0x00EADC70 */
    int32_t casing_total;      /* 0x00EADC74 */
    int32_t percent;           /* 0x00EADC7C */
} PharaohPyramidProgress;

typedef struct PharaohScriptedMonumentProgress {
    int32_t material;
    int32_t percent;
    int32_t material_total;
} PharaohScriptedMonumentProgress;

typedef struct PharaohMonumentStockProgress {
    int32_t material;
    int32_t percent;
    int32_t material_total;
} PharaohMonumentStockProgress;

typedef struct PharaohMonumentResources {
    int32_t first;   /* 0x00EADB34 */
    int32_t second;  /* 0x00EADB30 */
} PharaohMonumentResources;

typedef const char *(*PharaohMonumentNameFunction)(
    void *user_data, int32_t building_id);
typedef const char *(*PharaohMonumentResourceNameFunction)(
    void *user_data, int32_t resource);

typedef struct PharaohMonumentTokenContext {
    int32_t building_id;               /* 0x00EADD6C */
    int16_t building_type;             /* type of building_id */
    int16_t sphinx_stage;              /* current city word +433A */
    int32_t obelisk_progress;          /* building byte +55 (0x00799A2D) */
    PharaohMonumentResources resources;
    PharaohPyramidProgress pyramid;
    PharaohScriptedMonumentProgress caesareum;
    PharaohScriptedMonumentProgress lighthouse;
    PharaohScriptedMonumentProgress mausoleum;
    PharaohMonumentStockProgress library;
    int32_t abu_simbel_percent;        /* 0x00EADBD4 */
    int32_t sun_temple_material;       /* 0x00EADC3C */
    int32_t sun_temple_percent;        /* 0x00EADC40 */
    int32_t sun_temple_material_total; /* 0x00EADC44 */
    int32_t tomb_percent;              /* 0x00EADB4C */
    PharaohTextLookupFunction lookup_text;              /* 0x004CC110 */
    PharaohMonumentNameFunction monument_name;          /* 0x00510DC0 */
    PharaohMonumentResourceNameFunction resource_name;  /* 0x00510F90 */
    void *user_data;
    PharaohTextBuffer percent_buffer;
    PharaohTextBuffer courses_buffer;
    PharaohTextBuffer phrase_buffers[PHARAOH_MONUMENT_BUFFER_COUNT];
} PharaohMonumentTokenContext;

/* Original addresses 0x00447C20 through 0x00448270. */
const char *pharaoh_monument_token_name(
    const PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_percent_complete(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_courses_complete(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_needed_current_main(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_needed_current_secondary(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_needed_remainder_main(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_needed_remainder_secondary(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_loads_word(
    const PharaohMonumentTokenContext *context, int32_t count);
const char *pharaoh_monument_token_loads_current_main(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_loads_current_secondary(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_loads_remainder_main(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_loads_remainder_secondary(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_total_main(
    PharaohMonumentTokenContext *context);
const char *pharaoh_monument_token_total_secondary(
    PharaohMonumentTokenContext *context);

#endif
