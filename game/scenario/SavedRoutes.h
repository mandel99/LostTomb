#pragma once
#include "scenario/SavedGameStateRead.h"

typedef struct RouteMapObject {
    uint8_t kind, inUse, reserved02[2];
    int16_t x, y;
    uint8_t reserved08[4];
    uint16_t image;
    uint8_t reserved0e[84];
} RouteMapObject;

typedef struct RouteImage {
    uint8_t reserved00[12];
    int16_t width, height;
    uint8_t reserved10[48];
} RouteImage;

typedef struct SavedRouteBindings {
    void *userData;
    ChunkAllocate allocate; /* 0x00561A1D */
    ChunkFree release; /* 0x00561A2B */
    const RouteMapObject *objects; /* 0x0077F748, 200 records */
    const RouteImage *images; /* 0x010D6A00 */
    int32_t imageCount; /* 0x0126517C */
} SavedRouteBindings;

/* Native004D4720. Logical return is AL; callers do not consume upper EAX. */
uint8_t SavedRouteRebuild(EditorRoute *route,
    const SavedRouteBindings *bindings);
void SavedGameBindRouteSamples(SavedGameReadOperations *ops,
    SavedRouteBindings *bindings);
/* Native 00407F90, also reached from the saved-game write 004D4E20. */
void SavedRouteBindCities(EditorRoute *route,
    const SavedRouteBindings *bindings);
