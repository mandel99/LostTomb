#pragma once

#include "assets/SpriteLibraries.h"
#include "monuments/Definitions.h"
#include "walker/ModelTypes.h"

typedef struct SceneMonumentAssets {
    const SpriteLibraryLoadContext *libraries; /* 0x00F55BB0 */
    const int16_t *goalDefinitionIds;
    uint8_t *animationSet; /* 0x00784CBC */
    const int8_t *missionId; /* 0x00E38EA8 */
    const char *scenarioName;
    int32_t *pyramidStyle; /* 0x005E4EF4 */
    int32_t *extraScriptMonument;
    int32_t *mausoleumSize;
} SceneMonumentAssets;

typedef struct SceneEnemyAssets {
    const SpriteLibraryLoadContext *libraries;  /* 0x00F55BB0 */
    int16_t *enemyType;                                /* 0x007848FC */
    const EnemyModelTable *enemyModels;         /* 0x007083AC */
    FigureModelTable *figureModels;             /* 0x007090CC */
} SceneEnemyAssets;

/* Native004F4520,0053D970,004BC720; completed C providers reused from the
 * prior MissionMapLoader. These call the actual C sprite-library loader. */
void SceneLoadMonumentLibraries(const SceneMonumentAssets *c);
void SceneLoadExtraLibrary(const SceneMonumentAssets *c);
void SceneLoadObeliskLibrary(const SceneMonumentAssets *c,
    int32_t slot);
void SceneLoadObeliskLibraries(const SceneMonumentAssets *c);
void SceneInitializeEnemyProperties(const SceneEnemyAssets *c);
