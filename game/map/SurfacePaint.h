#pragma once

#include "building/ConstructionUndo.h"
#include "map/TerrainQueries.h"

typedef struct SurfacePaintContext {
    MapSurfaceContext *surface;
    const ConstructionUndoContext *backup;
    uint8_t *cleared; /* 0x00AE8E7C, BYTE grid */
    const ConstructionEntryPoints *entryPoints;
    uint32_t *placedCount; /* 0x00BC971C */
} SurfacePaintContext;

/* Complete native004754A0/004759E0. The first native physical argument is
 * unused and is omitted from these logical C APIs. Both returnvoid. Borrow
 * the actual shared map, backup and image/footprint tables; no replacement
 * preview surfaces or child callbacks. */
void ConstructionPaintPavedRoads(const SurfacePaintContext *,
    int32_t left, int32_t top, int32_t right, int32_t bottom);
void ConstructionPaintGardens(const SurfacePaintContext *,
    int32_t left, int32_t top, int32_t right, int32_t bottom);
