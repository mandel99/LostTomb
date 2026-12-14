#pragma once
#include "scenario/SavedGameStateRead.h"
#include "assets/SpriteLibraries.h"
#include "commerce/EmpireQueries.h"


typedef struct SavedRouteBindings {
    void *userData;
    ChunkAllocate allocate; /* 0x00561A1D */
    ChunkFree release; /* 0x00561A2B */
    const EmpireObjectRecord *objects; /* 0x0077F748, 200 records */
    const SpriteImageRecordContext *images; /* 0x010D69F8 */
    int32_t imageCount; /* 0x0126517C */
} SavedRouteBindings;

/* Native004D4720. Logical return is AL; callers do not consume upper EAX. */
uint8_t SavedRouteRebuild(EmpireRoute *route,
    const SavedRouteBindings *bindings);
void SavedGameBindRouteSamples(SavedGameReadOperations *ops,
    SavedRouteBindings *bindings);
/* Native 00407F90, also reached from the saved-game write 004D4E20. */
void SavedRouteBindCities(EmpireRoute *route,
    const SavedRouteBindings *bindings);
