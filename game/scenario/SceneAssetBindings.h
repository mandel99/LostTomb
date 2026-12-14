#pragma once

#include "scenario/SavedGameInitialize.h"
#include "scenario/SceneAssets.h"
#include "runtime/CitySound.h"
#include "runtime/BuildingModelLoading.h"
#include "runtime/FigureModelLoading.h"
#include "runtime/TaxSentimentModel.h"

typedef struct SceneAssetBindings {
    SettingsFile *settings;
    BuildingModelLoadContext *buildingModels;
    FigureModelLoadContext *figureModels;
    TaxSentimentModelLoadContext *taxModel;
    SceneMonumentAssets *monuments;
    SceneEnemyAssets *enemies;
    CitySoundInitializeContext *sound;
} SceneAssetBindings;

/* The caller keeps these contexts alive. Other initialization slots retain
 * their own C context bindings; no missing operation is replaced with a no-op. */
void SavedGameBindAssetSteps(
    SavedGameInitializeOperations *operations,
    SceneAssetBindings *bindings);
