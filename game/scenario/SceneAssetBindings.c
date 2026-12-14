#include "scenario/SceneAssetBindings.h"

static void BuildingModels(void *userData)
{
    SceneAssetBindings *const c = userData;
    (void)BuildingModelLoad(c->buildingModels);
}

static void FigureModels(void *userData)
{
    SceneAssetBindings *const c = userData;
    (void)FigureModelLoad(c->figureModels);
}

static void TaxModel(void *userData)
{
    SceneAssetBindings *const c = userData;
    (void)TaxSentimentModelLoad(c->taxModel);
}

static void MonumentScripts(void *userData)
{
    SceneAssetBindings *const c = userData;
    SceneLoadMonumentLibraries(c->monuments);
}

static void ExtraScripts(void *userData)
{
    SceneAssetBindings *const c = userData;
    SceneLoadExtraLibrary(c->monuments);
}

static void ObeliskScripts(void *userData)
{
    SceneAssetBindings *const c = userData;
    SceneLoadObeliskLibraries(c->monuments);
}

static void EnemyProperties(void *userData)
{
    SceneAssetBindings *const c = userData;
    SceneInitializeEnemyProperties(c->enemies);
}

static void CitySound(void *userData)
{
    SceneAssetBindings *const c = userData;
    SoundCityInitialize(c->sound);
}

void SavedGameBindAssetSteps(
    SavedGameInitializeOperations *operations,
    SceneAssetBindings *bindings)
{
    static const enum SavedGameInitializeStep steps[8] = {
        InitBuildingModel, InitFigureModel,
        InitTaxModel, InitMonumentScripts,
        InitExtraScripts, InitEnemyProperties,
        InitCitySound, InitObeliskScripts
    };
    static const SavedGameStep functions[8] = {
        BuildingModels, FigureModels, TaxModel, MonumentScripts,
        ExtraScripts, EnemyProperties, CitySound, ObeliskScripts
    };
    for (uint32_t i = 0; i < 8; ++i) {
        operations->step[steps[i]].userData = bindings;
        operations->step[steps[i]].apply = functions[i];
    }
}
