#ifndef PHARAOH_SCENARIO_SCENE_ASSETS_H
#define PHARAOH_SCENARIO_SCENE_ASSETS_H

#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/monuments/definitions.h"
#include "pharaoh/walker/model_types.h"

typedef struct PharaohSceneMonumentAssets {
    const PharaohSpriteLibraryLoadContext *libraries; /* 0x00F55BB0 */
    const int16_t *goal_definition_ids;
    uint8_t *animation_set; /* 0x00784CBC */
    const int8_t *mission_id; /* 0x00E38EA8 */
    const char *scenario_name;
    int32_t *pyramid_style; /* 0x005E4EF4 */
    int32_t *extra_script_monument;
    int32_t *mausoleum_size;
} PharaohSceneMonumentAssets;

typedef struct PharaohSceneEnemyAssets {
    const PharaohSpriteLibraryLoadContext *libraries;  /* 0x00F55BB0 */
    int16_t *enemy_type;                                /* 0x007848FC */
    const PharaohEnemyModelTable *enemy_models;         /* 0x007083AC */
    PharaohFigureModelTable *figure_models;             /* 0x007090CC */
} PharaohSceneEnemyAssets;

/* Native004F4520,0053D970,004BC720; completed C providers reused from the
 * prior MissionMapLoader. These call the actual C sprite-library loader. */
void pharaoh_scene_load_monument_libraries(const PharaohSceneMonumentAssets *c);
void pharaoh_scene_load_extra_library(const PharaohSceneMonumentAssets *c);
void pharaoh_scene_load_obelisk_library(const PharaohSceneMonumentAssets *c,
    int32_t slot);
void pharaoh_scene_load_obelisk_libraries(const PharaohSceneMonumentAssets *c);
void pharaoh_scene_initialize_enemy_properties(const PharaohSceneEnemyAssets *c);

#endif
