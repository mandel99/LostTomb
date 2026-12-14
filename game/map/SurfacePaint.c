#include "map/SurfacePaint.h"
#include "map/TerrainFlags.h"
#include "building/ConstructionCommitSupport.h"
#include "core/MemoryStrings.h"
#include "simulation/FloodSimulation.h"
#include <stddef.h>

_Static_assert(offsetof(FloodTile, isFloodplain) == 0x18,
    "native garden transient-object BYTE predicate");

static void RestorePaintMap(const SurfacePaintContext *c)
{
    MapSurfaceContext *s = c->surface;
    MemoryCopyForwardWords64(c->backup->savedTerrain,
        s->map->terrain, 0x32c40);
    MemoryCopyForwardWords64(c->backup->savedBytes[0],
        c->cleared, 0xcb10);
    MemoryCopyForwardWords64(c->backup->savedBytes[1],
        s->propertyFlags, 0xcb10);
    MemoryCopyForwardWords64(c->backup->savedBytes[2],
        s->edgeFlags, 0xcb10);
    MapRestoreFreeTileImages(s, c->backup->savedImages);
}

static void SortPaintBounds(uint32_t *left, uint32_t *top,
    uint32_t *right, uint32_t *bottom)
{
    uint32_t swap;
    if ((int32_t)*left > (int32_t)*right) {
        swap = *left; *left = *right; *right = swap;
    }
    if ((int32_t)*top > (int32_t)*bottom) {
        swap = *top; *top = *bottom; *bottom = swap;
    }
}

static void ClipPaintBounds(const MapTerrainView *map,
    uint32_t *left, uint32_t *top, uint32_t *right, uint32_t *bottom)
{
    if ((int32_t)*left < 0) *left = 0;
    if ((int32_t)*top < 0) *top = 0;
    if ((int32_t)*right >= map->width) *right = (uint32_t)map->width - 1u;
    if ((int32_t)*bottom >= map->height) *bottom = (uint32_t)map->height - 1u;
}

void ConstructionPaintPavedRoads(const SurfacePaintContext *c,
    int32_t leftIn, int32_t topIn, int32_t rightIn, int32_t bottomIn)
{
    MapSurfaceContext *s = c->surface;
    uint32_t left = (uint32_t)leftIn, top = (uint32_t)topIn;
    uint32_t right = (uint32_t)rightIn, bottom = (uint32_t)bottomIn;
    SortPaintBounds(&left, &top, &right, &bottom);
    RestorePaintMap(c);
    ClipPaintBounds(s->map, &left, &top, &right, &bottom);
    *c->placedCount = 0;
    uint32_t width = (uint32_t)s->map->width;
    const uint32_t tail = width - right - 1u + left;
    uint32_t cell = (uint32_t)s->map->origin + top * 228u + left;
    if ((int32_t)top <= (int32_t)bottom) {
        uint32_t rows = bottom - top + 1u;
        do {
            if ((int32_t)left <= (int32_t)right) {
                uint32_t columns = right - left + 1u;
                do {
                    const uint32_t flags = s->map->terrain[cell];
                    /* Native47B8E0 writes full EAX0/1 on every path;
                     * widening its logical-byte C result is therefore exact
                     * at this native TEST EAX consumer. */
                    if ((flags & TerrainFlagRoad) != 0 && (flags & (TerrainFlagWater|TerrainFlagBuilding)) == 0 &&
                        s->buildingIds[cell] == 0 &&
                        MapTileIsBuildableForEditorAt(
                            s->map->terrain, s->heightValues, (int32_t)cell) != 0) {
                        const uint8_t old = s->propertyFlags[cell];
                        if ((old & 0x80u) == 0) ++*c->placedCount;
                        s->imageIds[cell] = 0;
                        s->propertyFlags[cell] = (uint8_t)((old & 0xf0u) | 0x80u);
                        s->edgeFlags[cell] |= 0x40u;
                    }
                    ++cell;
                } while (--columns != 0);
                width = (uint32_t)s->map->width;
            }
            cell += (uint32_t)*s->borderSize + tail;
        } while (--rows != 0);
    }
    MapRefreshPavedRegion(s, 0, 0, (int32_t)(width - 1u),
        (int32_t)((uint32_t)s->map->height - 1u), 1);
}

void ConstructionPaintGardens(const SurfacePaintContext *c,
    int32_t leftIn, int32_t topIn, int32_t rightIn, int32_t bottomIn)
{
    MapSurfaceContext *s = c->surface;
    uint32_t left = (uint32_t)leftIn, top = (uint32_t)topIn;
    uint32_t right = (uint32_t)rightIn, bottom = (uint32_t)bottomIn;
    SortPaintBounds(&left, &top, &right, &bottom);
    RestorePaintMap(c);
    ClipPaintBounds(s->map, &left, &top, &right, &bottom);
    const uint32_t tail = (uint32_t)s->map->width - right - 1u + left;
    uint32_t cell = (uint32_t)s->map->origin + top * 228u + left;
    *c->placedCount = 0;
    for (uint32_t y = top; (int32_t)y <= (int32_t)bottom; ++y) {
        for (uint32_t x = left; (int32_t)x <= (int32_t)right; ++x) {
            if ((s->map->terrain[cell] & TerrainMaskNotClearOrFloodplain) == 0 &&
                (s->floodTiles[cell] == NULL ||
                    s->floodTiles[cell]->isFloodplain != 0) &&
                (uint8_t)ConstructionAreaHasEntryPoint(
                    c->entryPoints, (int32_t)x, (int32_t)y,
                    (int32_t)x, (int32_t)y) == 0) {
                ++*c->placedCount;
                s->map->terrain[cell] |= TerrainFlagGarden;
            }
            ++cell;
        }
        cell += (uint32_t)*s->borderSize + tail;
    }
    MapRefreshGardens(s);
}
