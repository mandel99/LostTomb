#pragma once

#include "scenario/SavedGameInitialize.h"
#include "scenario/SceneIndustry.h"
#include "scenario/SceneAssets.h"
#include "commerce/GranarySupply.h"
#include "commerce/GranaryRepair.h"
#include "monuments/ScenarioSlots.h"

typedef struct SceneStorage {
    SavedGameInitializeContext *initialize;
    BuildingTypeRecord *buildings;
    BuildingStorageRecord *storages;
    GranarySupplyContext *granarySupply;
    MonumentSlotContext *monuments;
    const SceneMonumentAssets *assetMonuments;
} SceneStorage;

void SavedGameBindStorageSteps(
    SavedGameInitializeOperations *ops, SceneStorage *c);
