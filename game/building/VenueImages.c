#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "building/VenueImages.h"
#include "map/RotatedBuildings.h"
#include <stddef.h>

_Static_assert(offsetof(BuildingRecord,venueOrientation)==0xd4 &&
    offsetof(BuildingRecord,nextPartBuildingId)==0x3a,
    "native adjacent venue fields");

/* Complete native004405C0; reuse prior orientation table. The image bank
 * remains live between the second-output and first-output writes. */
void VenueOrientationImages(int32_t viewOrientation,
    const uint32_t *baseImage, int32_t which,
    int32_t *mainImage, int32_t *nextImage)
{
    static const uint8_t offsets[4][2][2] = {
        {{1, 0}, {2, 3}},
        {{2, 3}, {0, 1}},
        {{0, 1}, {3, 2}},
        {{3, 2}, {1, 0}}
    };
    uint32_t view;
    if ((uint32_t)which > 1u || (uint32_t)viewOrientation > 6u ||
        (viewOrientation & 1) != 0) return;
    view = (uint32_t)viewOrientation / 2u;
    *nextImage = (int32_t)(*baseImage + offsets[view][which][1]);
    *mainImage = (int32_t)(*baseImage + offsets[view][which][0]);
}

/* Reused BridgePlace C. Native00440540 caches direction and linked ID before
 * querying images. Unsupported rules leave its second local undefined; this
 * owner retains the native valid-rule precondition instead of inventing an
 * extra input for stack garbage. */
void MapPublishVenueAdjacentImages(MapSurfaceContext *s,
    int32_t id,int32_t x,int32_t y)
{
    const int32_t direction=s->buildings[id].venueOrientation;
    const int32_t linked=s->buildings[id].nextPartBuildingId;
    int32_t first=id,second;
    VenueOrientationImages(*s->orientation,&s->groups[ImageGroupVenueRoad].firstImage,
        direction,&first,&second);
    const int32_t nextX=direction==0?x:(int32_t)((uint32_t)x+1u);
    const int32_t nextY=direction==0?(int32_t)((uint32_t)y+1u):y;
    MapPlaceSurfaceSquare(s,(uint16_t)id,x,y,1,1,(uint32_t)first,TerrainFlagBuilding);
    MapPlaceSurfaceSquare(s,(uint16_t)linked,nextX,nextY,1,1,(uint32_t)second,TerrainFlagBuilding);
}

static void PublishAdjacent(void *data,int32_t id,int32_t x,int32_t y)
{MapPublishVenueAdjacentImages(data,id,x,y);}
void RotatedBindVenueAdjacentImages(RotatedBuildingOperations *ops,
    MapSurfaceContext *s)
{ops->bandstandAdjacent=PublishAdjacent;ops->bandstandUserData=s;}
