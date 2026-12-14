#pragma once
#include "scenario/SavedGameInitialize.h"
#include "map/SurfaceTiles.h"
void SavedGameBindSurfaceStep(SavedGameInitializeOperations *operations,
    MapSurfaceContext *surface);
void SavedGameBindMoistureStep(SavedGameInitializeOperations *operations,
    MapSurfaceContext *surface);
