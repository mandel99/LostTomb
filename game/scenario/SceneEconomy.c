#include "scenario/SceneEconomy.h"

static void ObjectImages(void *userData)
{
    const SceneEconomy *c = userData;
    EmpireRefreshObjectImages(c->images);
}

static void CityImages(void *userData)
{
    const SceneEconomy *c = userData;
    EmpireRefreshCityImageDimensions(c->images);
}

static void Resources(void *userData)
{
    const SceneEconomy *c = userData;
    CityResourceDetermineAvailable(c->resources);
}

void SavedGameBindEconomySteps(
    SavedGameInitializeOperations *ops, SceneEconomy *c)
{
    ops->step[InitEmpireImages] =
        (SavedGameStepBinding){c, ObjectImages};
    ops->step[InitEmpireCityImages] =
        (SavedGameStepBinding){c, CityImages};
    ops->step[InitResources] =
        (SavedGameStepBinding){c, Resources};
}
