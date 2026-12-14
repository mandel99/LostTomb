#pragma once

#include "assets/SpriteLibraries.h"
#include "commerce/EmpireQueries.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    EditorRoutePointLimit = 50
};


_Static_assert(sizeof(EmpireRoutePoint) == 6,
    "route points use the native six-byte stride");

/* Complete C translations of Pharaoh.exe 0x004DD8D0 through 0x004DD920. */
int32_t EditorRouteLastPoint(const EmpireRoute *route);
bool EditorRouteClear(EmpireRoute *route);
void EditorRouteSetInUse(EmpireRoute *route, uint8_t value);
int32_t EditorRouteStartObject(const EmpireRoute *route);
int32_t EditorRouteEndObject(const EmpireRoute *route);
/* 0x00407F90 (thiscall): objects 0x0077F748, images 0x010D69F8 and their
 * count 0x0126517C. */
bool EditorRouteBindCities(EmpireRoute *route,
    const EmpireObjectRecord *objects,
    const SpriteImageRecordContext *images, int32_t imageCount);
int32_t EditorRoutePointAt(const EmpireRoute *route,
    int32_t x, int32_t y, uint8_t *onPoint);
