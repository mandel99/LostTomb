#pragma once

#include "scenario/SavedGameInitialize.h"
#include "commerce/ResourceSupply.h"
#include "commerce/EmpireImages.h"

typedef struct SceneEconomy {
    const ResourceAvailabilityContext *resources;
    const EmpireImagesContext *images;
} SceneEconomy;

void SavedGameBindEconomySteps(
    SavedGameInitializeOperations *ops, SceneEconomy *c);
