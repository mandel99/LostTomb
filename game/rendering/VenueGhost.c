/* Entertainment venue construction ghost. */
#include "rendering/VenueGhost.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include "map/OrientationIds.h"

static int32_t OrientationIndex(int32_t orientation)
{
    switch (orientation) {
    case OrientationTop: return 0;
    case OrientationRight: return 1;
    case OrientationBottom: return 2;
    case OrientationLeft: return 3;
    default: return -1;
    }
}

static int32_t GroundImage(const VenueGhostContext *c, int32_t kind, int32_t row, int32_t col)
{
    const int32_t o = OrientationIndex(*c->orientation);
    switch (kind) {
    case Booth: return (o < 0 ? 0 : c->boothLayouts[o][col + row * 2]) + *c->boothImages;
    case Bandstand: return (o < 0 ? 0 : c->bandstandLayouts[o][row * 3 + col]) + *c->bandstandImages;
    case Pavilion: return (o < 0 ? 0 : c->pavilionLayouts[o][col + row * 4]) + *c->pavilionImages;
    case FestivalSquare: return (o < 0 ? 0 : c->festivalSquareLayouts[o][row * 5 + col]) + *c->festivalSquareImages;
    default: return *c->plazaImage;
    }
}

static void DrawBoth(const VenueGhostOperations *o, int32_t image, int32_t x, int32_t y)
{
    o->drawImage(o->userData, image, x, y);
    o->drawTop(o->userData, image, x, y);
}

void VenueGhostDraw(const VenueGhostContext *c,
    const VenueGhostOperations *o, int32_t kind)
{
    const int32_t x0 = *c->tileX, y0 = *c->tileY;
    const int32_t size = kind == Booth ? 2 : kind == Bandstand ? 3 : kind == Pavilion ? 4 : kind == FestivalSquare ? 5 : 1;
    const int hasStage = kind == Bandstand || kind == Booth || kind == Pavilion;
    const int hasBooth = kind == Bandstand || kind == Pavilion;
    const int hasPavilion = kind == Pavilion;
    int32_t pavX = x0, pavY = y0, boothX = x0, boothY = y0, stageX = x0, stageY = y0;
    int32_t boothDir = 0, slot = 0;
    int blocked;

    if (o->siteValid(o->userData, kind) != 0) {
        *c->drawMask = 0x1fe3;
        *c->placementOk = 1;
        blocked = 0;
    } else {
        *c->drawMask = 0xf863;
        *c->placementOk = 0;
        blocked = 1;
    }
    o->fillRoadGrid(o->userData, x0, y0, kind);
    if (hasPavilion) {
        slot = o->selectSlot(o->userData, x0, y0, &pavX, &pavY, kind, 0x21);
        if (slot == -1) {
            blocked = 1;
        }
    }
    if (hasBooth) {
        boothDir = o->selectSlot(o->userData, x0, y0, &boothX, &boothY, kind, 0x1e);
        if (boothDir == -1) {
            blocked = 1;
        }
    }
    if (hasStage) {
        slot = o->selectSlot(o->userData, x0, y0, &stageX, &stageY, kind, 0x1f);
    }
    if (slot == -1) {
        blocked = 1;
    }
    for (int32_t row = 0, y = y0; row < size; ++row, ++y) {
        for (int32_t col = 0; col < size; ++col) {
            const int32_t x = x0 + col;
            int32_t px = 0, py = 0, first = 0, second = 0;
            o->tileToPixel(o->userData, x, y, &px, &py);
            if (blocked) {
                o->drawMasked(o->userData, *c->arrowImage, px, py, 0xfffff863u);
                continue;
            }
            if (hasStage && x == stageX && y == stageY) {
                DrawBoth(o, *c->stageImage, px, py);
                continue;
            }
            if (hasBooth) {
                if (x == boothX && y == boothY) {
                    o->venueImages(o->userData, boothDir, &first, &second);
                    DrawBoth(o, first, px, py);
                    continue;
                }
                if (boothDir != 0 ? (x == boothX + 1 && y == boothY)
                        : (x == boothX && y == boothY + 1)) {
                    o->venueImages(o->userData, boothDir, &first, &second);
                    DrawBoth(o, second, px, py);
                    continue;
                }
            }
            if (hasPavilion) {
                if (x == pavX && y == pavY) {
                    switch (*c->orientation) {
                    case OrientationRight: o->tileToPixel(o->userData, x + 1, y, &px, &py); break;
                    case OrientationBottom: o->tileToPixel(o->userData, x + 1, y + 1, &px, &py); break;
                    case OrientationLeft: o->tileToPixel(o->userData, x, y + 1, &px, &py); break;
                    default: break;
                    }
                    DrawBoth(o, *c->pavilionImage, px, py);
                    continue;
                }
                if (x >= pavX && y >= pavY && x < pavX + 2 && y < pavY + 2) {
                    continue;
                }
            }
            o->drawImage(o->userData, GroundImage(c, kind, row, col), px, py);
        }
    }
    *c->drawMask = 0;
    *c->placementOk = blocked == 0;
}
