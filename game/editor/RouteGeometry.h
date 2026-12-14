#pragma once

#include "assets/SpriteLibraries.h"
#include "commerce/EmpireQueries.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    EditorRoutePointLimit = 50
};

typedef struct EditorRoutePoint {
    int16_t x;
    int16_t y;
    uint8_t segment;
    uint8_t padding;
} EditorRoutePoint;

typedef struct EditorRoute {
    uint8_t spacing;
    uint8_t padding0[3];
    EditorRoutePoint *samples;
    EditorRoutePoint points[EditorRoutePointLimit];
    int32_t sampleCount;
    int32_t capacity;
    int16_t firstCity;
    int16_t lastCity;
    uint8_t kind;
    uint8_t pointCount;
    uint8_t enabled;
    uint8_t padding1;
} EditorRoute;

_Static_assert(sizeof(EditorRoutePoint) == 6,
    "route points use the native six-byte stride");
_Static_assert(sizeof(EditorRoute) == 0x144 &&
    offsetof(EditorRoute, sampleCount) == 0x134 &&
    offsetof(EditorRoute, capacity) == 0x138 &&
    offsetof(EditorRoute, pointCount) == 0x141,
    "editor route must keep the native 324-byte layout");

/* Complete C translations of Pharaoh.exe 0x004DD8D0 through 0x004DD920. */
int32_t EditorRouteLastPoint(const EditorRoute *route);
bool EditorRouteClear(EditorRoute *route);
void EditorRouteSetInUse(EditorRoute *route, uint8_t value);
int32_t EditorRouteStartObject(const EditorRoute *route);
int32_t EditorRouteEndObject(const EditorRoute *route);
/* 0x00407F90 (thiscall): objects 0x0077F748, images 0x010D69F8 and their
 * count 0x0126517C. */
bool EditorRouteBindCities(EditorRoute *route,
    const EmpireObjectRecord *objects,
    const SpriteImageRecordContext *images, int32_t imageCount);
int32_t EditorRoutePointAt(const EditorRoute *route,
    int32_t x, int32_t y, uint8_t *onPoint);
