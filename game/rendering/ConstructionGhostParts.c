/* Tile-mask previews: four checked squares and the sun temple footprint. */
#include "map/TerrainFlags.h"
#include "rendering/ConstructionGhostParts.h"
#include "map/OrientationIds.h"

_Static_assert(sizeof(GatehouseImagePart) == 16 && sizeof(MonumentImagePart) == 0x34,
    "native ghost square and sun temple part records");

/* Ghost tints (RGB565): green where a part fits, red where it does not;
   the gatehouse square keeps the native sign-extended red. */
enum { MaskFree = 0x1fe3, MaskBlocked = 0xf863, MaskBlockedWord = MaskBlocked - 0x10000,
    SunParts = 100, PartDwords = 13 };

static void Project(const GhostPartsContext *c, int32_t x, int32_t y,
    int32_t *px, int32_t *py)
{
    CityViewTileToPixel(c->view->state, c->view->projection, c->view->mapBounds,
        x, y, px, py);
}

/* 0x004C0040: each square is offset by (+0x0C, +0x08) for orientation 0,
   (+0x08, +0x0C) for 1, and not at all otherwise; its tiles are red (0xFFFFF863) where the
   floodplain check (when required) passes and the tile is blocked, else green. */
void GhostDrawSquares(const GhostPartsContext *c, int32_t x, int32_t y,
    int32_t orientation)
{
    for (int32_t i = 0; i < 4; ++i) {
        const GatehouseImagePart *q = &c->squares[i];
        int32_t sx = x, sy = y, px, py;

        if (orientation == 0) {
            sx = q->dx + x;
            sy = y + q->dy;
        } else if (orientation == 1) {
            sx = x + q->dy;
            sy = q->dx + y;
        }
        Project(c, sx, sy, &px, &py);
        for (int32_t row = 0; row < q->size; ++row) {
            for (int32_t col = 0; col < q->size; ++col) {
                const int32_t tx = sx + row, ty = sy + col;
                uint32_t mask = MaskFree;
                Project(c, tx, ty, &px, &py);
                if (((uint8_t)q->onRoad == 0 ||
                        MapEmptyRectangleFits(c->surface, tx, ty, 1, 1, TerrainFlagRoad, 0, 0) != 0) &&
                        MapEmptyRectangleFits(c->surface, tx, ty, 1, 1, -1, 0, 0) == 0) {
                    mask = (uint32_t)(int32_t)MaskBlockedWord;
                }
                (void)ImageDrawMasked(c->images, *c->ghostImage, px, py, mask);
            }
        }
    }
}

/* 0x00541C00: every sun temple part is drawn with the tile offsets of its
   footprint size; green when the site can be placed, else 0xF863. */
void GhostDrawSunTemple(const GhostPartsContext *c)
{
    const uint32_t mask = SunTempleCanPlace(c->placement, c->sunParts,
        *c->cursorCell) != 0 ? MaskFree : MaskBlocked;
    const int32_t rotation = *c->viewOrientation / 2;
    /* 0x00541AE0 reads the rows from 0x00601DD8, the views from 0x00601DE0. */
    const int32_t *parts = (const int32_t *)(const void *)&c->sunParts[0].size;
    const int32_t stepX = *c->tileWidth + 1, stepY = *c->tileHeight;
    int32_t px, py;

    Project(c, *c->cursorX, *c->cursorY, &px, &py);
    for (int32_t part = 0; part < SunParts; ++part) {
        const int32_t *p = parts + part * PartDwords;
        const int32_t size = p[0];
        const int32_t count = c->offsetCounts[size];
        int32_t x = p[3 + rotation] + px;
        int32_t y = *c->tileHeight + py + p[7 + rotation];

        if (size > 1) {
            if (*c->viewOrientation == OrientationRight) {
                x += (size - 1) * stepX;
                y -= (size - 1) * stepY;
            } else if (*c->viewOrientation == OrientationBottom) {
                y -= (size - 1) * stepY * 2;
            } else if (*c->viewOrientation == OrientationLeft) {
                x -= (size - 1) * stepX;
                y -= (size - 1) * stepY;
            }
        }
        for (int32_t i = 0; i < count; ++i) {
            (void)ImageDrawMasked(c->images, *c->ghostImage, c->tileOffsets[i][0] + x,
                (c->tileOffsets[i][1] - *c->tileHeight) + y, mask);
        }
    }
}

/* 0x004BFCD0: R toggles the cursor orientation; an invalid site falls back
   to the square check preview, otherwise the four gatehouse parts are drawn
   green in rotation order. */
void GhostDrawGatehouse(const GhostPartsContext *c)
{
    int32_t status = CityGodWithStatus(c->godStatuses, 2);
    const int32_t x = *c->cursorX, y = *c->cursorY;
    int32_t terrainGroup, rotation;

    if (status == -1) {
        status = CityGodWithStatus(c->godStatuses, 1);
        if (status == -1) {
            status = 0;
        }
    }
    terrainGroup = c->terrainImageGroups[status];
    if ((uint16_t)c->asyncKeyState('R') == 0x8001u) {
        *c->cursorOrientation = *c->cursorOrientation != 1;
    }
    if (GatehouseSiteFits(c->surface, c->squares, x, y, *c->cursorOrientation) == 0) {
        *c->placementBlocked = 0;
        GhostDrawSquares(c, x, y, *c->cursorOrientation);
        return;
    }
    rotation = *c->viewOrientation + *c->cursorOrientation;
    if (rotation >= 8) {
        rotation -= 8;
    }
    for (int32_t i = 0; i < 4; ++i) {
        const int32_t index = c->partOrders[rotation][i];
        const GatehouseImagePart *q = &c->squares[index];
        const int32_t frame = rotation == 0 || rotation == 3 || rotation == 4 || rotation == 7;
        int32_t tx = x, ty = y, group, image, px, py;
        UpperSpriteDrawContext top;

        if (*c->cursorOrientation == 0) {
            tx = q->dx + x;
            ty = q->dy + y;
        } else if (*c->cursorOrientation == 1) {
            tx = q->dy + x;
            ty = q->dx + y;
        }
        if (*c->viewOrientation == OrientationRight) {
            tx += q->size - 1;
        } else if (*c->viewOrientation == OrientationBottom) {
            tx += q->size - 1;
            ty += q->size - 1;
        } else if (*c->viewOrientation != OrientationTop) {
            ty += q->size - 1;
        }
        group = c->partImageGroups[i];
        if (group == 0x1ae) {
            group = terrainGroup;
        }
        image = c->imageGroups[group].firstImage + frame;
        Project(c, tx, ty, &px, &py);
        *c->tint = 0x1fe3;
        (void)ImageDraw(c->images, image, px, py);
        top = *c->upper;
        top.tintMask = *c->tint;
        (void)ImageDrawIsometricTop(&top, image, px, py);
        *c->tint = 0;
    }
}
