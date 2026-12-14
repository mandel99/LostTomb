#pragma once

#include "scenario/SceneAssetBindings.h"
#include "scenario/SceneRecords.h"
#include "scenario/SceneRouting.h"
#include "scenario/SceneCounts.h"
#include "scenario/SceneUi.h"
#include "scenario/SceneStorage.h"
#include "scenario/SceneSurface.h"
#include "scenario/SceneEconomy.h"
#include "building/KingdomAccess.h"
#include "map/RotatedBuildings.h"
#include "commerce/ExportKeep.h"
#include "simulation/FloodBuild.h"
#include "monuments/PyramidImages.h"

/* All contexts and live scene buffers remain caller-owned. All45 direct
 * initialization slots have C owners. Every deeper operation must also have
 * a real provider before host attachment. */
typedef struct SceneInitializeBindings {
    SavedGameInitializeContext *initialize;
    SceneAssetBindings *assets;
    SceneRecords *records;
    SceneRouting *routing;
    SceneCounts *counts;
    SceneUi *ui;
    SceneStorage *storage;
    SceneEconomy *economy;
    MapSurfaceContext *surface;
    BuildingAccessContext *kingdom;
    RotatedBuildingContext *rotated;
    ExportKeepContext *exportKeep;
    FloodBuildContext *floods;
    FloodListsContext *floodLists;
    FloodBuildOperations *floodOperations;
    /* Configure remaining rotated providers before bind_scene. Their bindings
     * are snapshotted here; venue/pyramid services and their live contexts are
     * owned by this record, which must outlive the initialized scene. */
    RotatedBuildingOperations rotatedOperations;
    PyramidImageContext pyramidImages;
} SceneInitializeBindings;

struct SavedSceneStorage;
/* Rebind serialized scene aliases after each full read, before initialize.
 * All contexts, transient buffers and real child providers must already be
 * supplied. This does not initialize or replace any child operation. */
void SavedGameBindSceneStorage(SceneInitializeBindings *bindings,
    struct SavedSceneStorage *scene,
    const SavedGameReadContext *reader);

void SavedGameBindScene(
    SavedGameInitializeOperations *operations,
    SceneInitializeBindings *bindings);
