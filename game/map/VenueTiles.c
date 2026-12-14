#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "map/VenueTiles.h"
#include "building/BuildingTypeIds.h"

#include "map/SurfaceTiles.h"
#include "map/OrientationIds.h"

/* Exact native DWORD offsets at005D2078..005D23D7, four orientations per venue. */
static const int32_t venueOffsets[216] = {
    0,1,2,3,2,0,3,1,3,2,1,0,
    1,3,0,2,0,1,2,3,4,5,6,7,
    8,6,3,0,7,4,1,8,5,2,8,7,
    6,5,4,3,2,1,0,2,5,8,1,4,
    7,0,3,6,0,1,2,3,4,5,6,7,
    8,9,10,11,12,13,14,15,12,8,4,0,
    13,9,5,1,14,10,6,2,15,11,7,3,
    15,14,13,12,11,10,9,8,7,6,5,4,
    3,2,1,0,3,7,11,15,2,6,10,14,
    1,5,9,13,0,4,8,12,0,1,2,3,
    4,5,6,7,8,9,10,11,12,13,14,15,
    16,17,18,19,20,21,22,23,24,20,15,10,
    5,0,21,16,11,6,1,22,17,12,7,2,
    23,18,13,8,3,24,19,14,9,4,24,23,
    22,21,20,19,18,17,16,15,14,13,12,11,
    10,9,8,7,6,5,4,3,2,1,0,4,
    9,14,19,24,3,8,13,18,23,2,7,12,
    17,22,1,6,11,16,21,0,5,10,15,20,
};

void MapBindVenueTiles(VenueTileContext *c,
    const MapSurfaceContext *s)
{
    c->images=s->imageIds;
    c->terrain=s->map->terrain;
    c->buildingIds=(uint16_t *)(void *)s->buildingIds;
    c->buildingFootprints=s->propertyFlags;
    c->random=s->random;
    c->edges=s->edgeFlags;
    c->orientation=(uint32_t)*s->orientation;
    c->skipImageA=s->groups[ImageGroupBooth].firstImage;
    c->plazaImageBase=s->groups[ImageGroupVenueRoad].firstImage;
    c->skipImageB=s->groups[ImageGroupPavilion].firstImage;
    c->randomPlazaBase=s->groups[ImageGroupGarden].firstImage;
    c->defaultVenueImage=s->groups[ImageGroupPlazaTiles].firstImage;
    c->venueImageBase2x2=s->groups[ImageGroupBoothStages].firstImage;
    c->venueImageBase3x3=s->groups[ImageGroupBandstand].firstImage;
    c->venueImageBase4x4=s->groups[ImageGroupPavilionStages].firstImage;
    c->venueImageBase5x5=s->groups[ImageGroupFestivalSquare].firstImage;
    c->venueOffsets=venueOffsets;
}

enum {
    MapRowStride = 228
};

/* Complete C translation of Pharaoh.exe 0x00440060. */
void MapAddVenuePlazaTiles(VenueTileContext *context,
    uint32_t gridOffset, int32_t buildingType, uint16_t buildingId)
{
    uint32_t size = 1;
    int32_t venue = -1;
    uint32_t orientation;
    uint32_t row;
    uint32_t column;

    if (buildingType == Booth) {
        size = 2;
        venue = 0;
    } else if (buildingType == Bandstand) {
        size = 3;
        venue = 1;
    } else if (buildingType == Pavilion) {
        size = 4;
        venue = 2;
    } else if (buildingType == FestivalSquare) {
        size = 5;
        venue = 3;
    }

    if (context->orientation == OrientationTop) orientation = 0;
    else if (context->orientation == OrientationRight) orientation = 1;
    else if (context->orientation == OrientationBottom) orientation = 2;
    else orientation = 3;

    for (row = 0; row < size; ++row) {
        for (column = 0; column < size; ++column) {
            const uint32_t offset = gridOffset +
                row * MapRowStride + column;
            const uint32_t oldImage = context->images[offset];
            uint32_t oldTerrain;
            uint32_t terrain;

            if (buildingType != FestivalSquare &&
                (oldImage == context->skipImageA ||
                 oldImage == context->plazaImageBase ||
                 oldImage == context->plazaImageBase + 1u ||
                 oldImage == context->plazaImageBase + 2u ||
                 oldImage == context->plazaImageBase + 3u ||
                 oldImage == context->skipImageB)) continue;

            oldTerrain = context->terrain[offset];
            terrain = (oldTerrain & (TerrainMaskKeptOnClear|TerrainFlagRoad)) | TerrainFlagBuilding;
            context->buildingIds[offset] = buildingId;
            context->terrain[offset] = terrain;
            context->buildingFootprints[offset] &= 0x60u;

            if ((oldTerrain & TerrainFlagRoad) == 0u &&
                buildingType != FestivalSquare) {
                context->terrain[offset] = terrain | TerrainFlagGarden;
                context->images[offset] = context->randomPlazaBase +
                    (context->random[offset] & 3u);
            } else {
                if (venue >= 0) {
                    /* Per venue: 4 orientations of size*size offsets. */
                    static const uint32_t starts[4] = {0,16,52,116};
                    const uint32_t bases[4] = {context->venueImageBase2x2,
                        context->venueImageBase3x3, context->venueImageBase4x4,
                        context->venueImageBase5x5};
                    context->images[offset] = bases[venue] +
                        context->venueOffsets[starts[venue] + orientation * size * size +
                            row * size + column];
                } else {
                    context->images[offset] = context->defaultVenueImage;
                }
                context->citizenRouting[offset] = 0;
            }
            context->edges[offset] |= 0x40u;
        }
    }
}
