#include "scenario/SceneSurface.h"
#include "map/Moisture.h"

static void RebuildMapTiles(void *userData)
{
    MapRefreshAllTiles(userData);
}

void SavedGameBindSurfaceStep(SavedGameInitializeOperations *operations,
    MapSurfaceContext *surface)
{
    operations->step[InitMapTiles]=(SavedGameStepBinding){
        surface,RebuildMapTiles};
}

static void RevalidateWaterImages(void *userData)
{
    MapRevalidateWaterImages(userData);
}

void SavedGameBindMoistureStep(SavedGameInitializeOperations *operations,
    MapSurfaceContext *surface)
{
    operations->step[InitFloodRevalidation]=(SavedGameStepBinding){
        surface,RevalidateWaterImages};
}
