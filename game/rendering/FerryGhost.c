/* Ferry landing placement ghost. */
#include "rendering/FerryGhost.h"

#include <stddef.h>
#include <string.h>
#include "building/TypeQueries.h"

#include "runtime/CityView.h"
#include "walker/WalkerMotionIds.h"

static const BuildingTypeRecord *BuildingAt(const FerryGhostContext *c, int32_t id)
{
    return (const BuildingTypeRecord *)(const void *)c->buildings + id;
}

uint8_t FerryGhostScan(const FerryGhostContext *c,
    const FerryGhostOperations *o, int32_t direction, int32_t x, int32_t y,
    int32_t pixelX, int32_t pixelY, int32_t range)
{
    const int32_t rows = range * 2;
    const int32_t origin = x + y * 0xe4 + *c->mapGridStart;
    const int32_t facing = (direction + 4) % 8;
    int32_t half = 0, pathCount = 0;
    /* Native frame slots: kept across tiles until the projection writes them. */
    int32_t gx = 0, gy = 0;
    uint8_t drawn = 0;

    for (int32_t i = 0, back = 0; i <= rows; ++i, --back) {
        for (int32_t j = -half, k = half; j <= half; ++j, --k) {
            int32_t dx, dy, tx, ty, tile, water, shore, px = pixelX, py = pixelY;

            switch (direction) {
            case WalkerDirectionTop: dx = j; dy = back; break;
            case WalkerDirectionRight: dx = i; dy = k; break;
            case WalkerDirectionBottom: dx = k; dy = i; break;
            default: dx = back; dy = j; break;
            }
            tx = dx + x;
            ty = dy + y;
            o->tileToPixel(o->userData, tx, ty, &px, &py);
            tile = *c->mapGridStart + ty * 0xe4 + dx + x;
            water = o->waterOrientation(o->userData, tx, ty, 1, 0);
            if (o->isLanding(o->userData, tile) != 0
                    && BuildingAt(c, c->buildingIds[tile])->linkedFerryBuildingId == -1
                    && tile != origin && c->buildingIds[tile] != c->buildingIds[origin]) {
                int32_t image;
                o->tileToPixel(o->userData, tx, ty, &gx, &gy);
                *c->drawMask = 0x1fe3;
                image = c->imageGroups[*c->ghostGroup][1] + *c->ghostOffset
                    + CityViewRelativeDirection(facing, *c->viewOrientation);
                o->drawImage(o->userData, image, gx, gy);
                o->drawTop(o->userData, image, gx, gy);
                *c->drawMask = 0;
                drawn = 1;
            }
            shore = (int32_t)(o->shorePattern(o->userData, tx, ty, 0) * 2u);
            if (shore == facing && water == 0
                    && o->routeValid(o->userData, tx, ty, x, y, 2, shore, facing, NULL,
                        &pathCount) != 0) {
                for (int32_t a = 0; a < 4; ++a) {
                    o->drawMasked(o->userData, *c->arrowImage, c->arrowOffsets[a][0] + px,
                        c->arrowOffsets[a][1] + py, 0x1fe3);
                }
                drawn = 1;
            }
        }
        if (++half > 5) {
            half = 5;
        }
    }
    return drawn;
}

static int32_t GhostImage(const FerryGhostContext *c, int32_t direction)
{
    return c->imageGroups[*c->ghostGroup][1] + *c->ghostOffset
        + CityViewRelativeDirection(direction, *c->viewOrientation);
}

static void DrawGhost(const FerryGhostContext *c, const FerryGhostOperations *o,
    int32_t direction, int32_t x, int32_t y)
{
    int32_t image;

    *c->drawMask = 0x1fe3;
    image = GhostImage(c, direction);
    o->drawImage(o->userData, image, x, y);
    o->drawTop(o->userData, image, x, y);
    *c->drawMask = 0;
}

static void DrawBlocked(const FerryGhostContext *c, const FerryGhostOperations *o,
    int32_t px, int32_t py)
{
    *c->routeOk = 0;
    for (int32_t a = 0; a < 4; ++a) {
        o->drawMasked(o->userData, *c->arrowImage, c->arrowOffsets[a][0] + px,
            c->arrowOffsets[a][1] + py, 0xfffff863u);
    }
}

static int FreeLanding(const FerryGhostContext *c, const FerryGhostOperations *o,
    int32_t tile)
{
    /* The native loads the tile's building (0x00B4E6FC) before 0x00486CF0. */
    const int32_t building = c->buildingIds[tile];

    return o->isLanding(o->userData, tile) != 0
        && BuildingAt(c, building)->linkedFerryBuildingId == -1;
}

void FerryGhostDraw(const FerryGhostContext *c,
    const FerryGhostOperations *o)
{
    const int32_t x = *c->tileX, y = *c->tileY;
    int32_t px = 0, py = 0;

    *c->routeOk = 0;
    o->tileToPixel(o->userData, x, y, &px, &py);
    if (*c->secondLanding == 0) {
        int32_t direction = *c->direction, water;
        uint8_t ghost = 0;

        o->prepareFirstLanding(o->userData, x, y, 0);
        if (direction < 0) {
            direction += 8;
        }
        *c->pendingRoute = 0;
        water = o->waterOrientation(o->userData, x, y, 1, 0);
        if (FreeLanding(c, o, *c->tile)) {
            ghost = 1;
            (void)FerryGhostScan(c, o, direction, x, y, px, py, *c->range);
            DrawGhost(c, o, direction, px, py);
        }
        if (water == 0 && FerryGhostScan(c, o, direction, x, y, px, py, *c->range) != 0) {
            *c->routeOk = 1;
            o->markRoute(o->userData, 0, 0);
            *c->drawMask = 0;
            return;
        }
        if (ghost == 0) {
            DrawBlocked(c, o, px, py);
        }
        return;
    } else {
        int32_t path[0xfa];
        int32_t count = 0, bpx = 0, bpy = 0;
        const int32_t first = *c->firstBuilding;
        const BuildingTypeRecord *b = BuildingAt(c, first);
        const int32_t shore = (int32_t)(o->shorePattern(o->userData, x, y, 0) * 2u);
        const uint32_t layout = b->size;
        int16_t bx, by;
        int32_t facing;

        memset(path, 0xff, sizeof path);
        bx = b->x;
        by = b->y;
        facing = b->industryOrientation * 2;
        if (o->isLanding(o->userData, *c->tile) != 0 && c->buildingIds[*c->tile] != first
                && BuildingAt(c, c->buildingIds[*c->tile])->linkedFerryBuildingId == -1) {
            DrawGhost(c, o, shore, px, py);
            return;
        }
        o->tileToPixel(o->userData, bx, by, &bpx, &bpy);
        (void)FerryGhostScan(c, o, facing, bx, by, bpx, bpy, *c->range);
        if (o->routeValid(o->userData, x, y, bx, by, layout, shore, (facing + 4) % 8,
                (uint32_t *)path, &count) == 1) {
            *c->routeOk = 1;
            o->markRoute(o->userData, 0, 0);
            return;
        }
        DrawBlocked(c, o, px, py);
    }
}
