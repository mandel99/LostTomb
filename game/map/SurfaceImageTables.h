#pragma once
#include "map/ImageContext.h"
typedef struct SurfaceImageTables {
    MapImageContextRecord fault[17];
    MapImageContextRecord terrain4000[48];
    MapImageContextRecord terrain4000Flood[15];
    MapImageContextRecord floodplain[26];
    MapImageContextRecord channel[16];
    MapImageContextRecord water[48];
    MapImageContextRecord bank[192];
    MapImageContextRecord pavedRoad[48];
    MapImageContextRecord dirtRoad[17];
    MapImageContextRecord waterAuxiliary[48]; /* 5CA958 */
    MapImageContextRecord elevationAuxiliary[14]; /* 5CBDC8 */
} SurfaceImageTables;
/* Initial process-lifetime data. Use a mutable copy and retain its frame
 * bytes across updates and mission loads, as the original globals do. */
extern const SurfaceImageTables surfaceImageInitialTables;
struct MapSurfaceContext;
void MapSurfaceBindImageTables(struct MapSurfaceContext *context,
    SurfaceImageTables *tables);
