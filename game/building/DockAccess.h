#pragma once

#include "map/WaterRouting.h"
#include "map/BuildingAccessQueries.h"

typedef struct DockAccessContext {
    const WaterRoutingContext *water;
    const RoadAccessMap *access; /* Shares water->distance. */
    const int16_t *riverEntryX; /* 0x00784C8C, signed WORD */
    const int16_t *riverEntryY; /* 0x00784C8E, signed WORD */
    BuildingTypeRecord *buildings; /* 0x007999D8, 264-byte records */
    const int32_t *highestBuildingId; /* 0x0078D790, reloaded each pass */
} DockAccessContext;

/* Complete native00457AC0, full EAX0/1; child status does not short-circuit. */
uint32_t DockIsConnectedToOpenWater(
    const DockAccessContext *, int32_t x, int32_t y);
/* Complete native00457A40. Updates only live kinds75/192 with byte05==0. */
void DocksRefreshWaterAccess(const DockAccessContext *);
