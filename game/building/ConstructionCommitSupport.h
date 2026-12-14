#pragma once
#include "map/SurfaceTiles.h"
#include "map/TerrainQueries.h"
#include "map/RoadAccess.h"
#include "runtime/CityWarning.h"

typedef struct ConstructionAccessWarnings {
    const uint32_t *editorActive,*warningShown; /* 0x00605A3C 0x00E94E20 */
    const int32_t *problemMessages; /* 0x00E950D4 */
    CityWarningContext *warnings;
    RoadAccessContext *roads;
    const MapTerrainView *map;
    const int32_t (*patterns)[24]; /* 0x005CC9E0 */
} ConstructionAccessWarnings;
void ConstructionWarningRoadAccess(const ConstructionAccessWarnings *c,
    int32_t tool,int32_t x,int32_t y,int32_t size);
void ConstructionWarningTower(const ConstructionAccessWarnings *c,
    int32_t tool,int32_t x,int32_t y,int32_t layout);
void MapRestoreFreeTileImages(const MapSurfaceContext *surface,
    const uint32_t *backupImages);
void ConstructionFerryLandingPlaced(uint32_t *ferryState,
    const int32_t *building,CityWarningContext *warnings,MapBuildingUndo *undo);
/* Complete native00485080; real525-slot undo pools and live264-byte records. */
void MapUndoReleaseReservations(MapBuildingUndo *undo,
    BuildingTypeRecord *live);
