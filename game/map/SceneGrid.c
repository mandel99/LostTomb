#include "map/TerrainFlags.h"
#include "map/SceneGrid.h"

/* Complete C translation of Pharaoh.exe 0x0046F7B0. */
void MapGridInitialize(const MapGridInitializeContext *c)
{
    CityMapBounds *const b = c->bounds;
    int32_t y, topHalfLeftX;

    b->minimumX = (MapGridWidth - *c->width) / 2;
    b->minimumY = (MapGridWidth - *c->height) / 2;
    b->maximumX = b->minimumX + *c->width - 1;
    b->maximumY = b->minimumY + *c->height - 1;
    b->centerX = (b->maximumX + b->minimumX) / 2;
    b->centerY = (b->maximumY + b->minimumY) / 2;
    topHalfLeftX = b->centerY - b->minimumY + b->minimumX;
    for (y = b->minimumY; y <= b->maximumY; ++y, --topHalfLeftX) {
        const int32_t row = y - b->minimumY;
        int32_t leftX = topHalfLeftX;
        if (y > b->centerY) leftX = b->minimumX - b->centerY + y - 1;
        c->rowXStart[row] = leftX - b->minimumX;
        c->rowXEnd[row] = (b->centerX - leftX) * 2 + 2 - b->minimumX +
            leftX;
        c->rowStartOffset[row] = leftX + y * MapGridWidth;
    }
}

/* Complete C translation of Pharaoh.exe 0x004771C0. */
void MapTerrainShrubToTree(const MapTerrainRowsContext *c)
{
    const int32_t rows = *c->rowCount;
    int32_t row;
    for (row = 0; row < rows; ++row) {
        uint32_t remaining;
        uint32_t *tile;
        if (c->rowXStart[row] >= c->rowXEnd[row]) continue;
        remaining = (uint32_t)c->rowXEnd[row] - (uint32_t)c->rowXStart[row];
        tile = c->terrain + c->rowStartOffset[row];
        do {
            if ((*tile & TerrainFlagShrub) != 0) *tile = (*tile & ~(uint32_t)TerrainFlagShrub) | TerrainFlagTree;
            ++tile;
        } while (--remaining != 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x00476750. */
void MapTerrainMarkGardens(const MapGardenMarkContext *c)
{
    const int32_t first = *c->firstGardenImage;
    int32_t row;
    for (row = 0; row < *c->rowCount; ++row) {
        uint32_t remaining;
        int32_t tile;
        if (c->rowXStart[row] >= c->rowXEnd[row]) continue;
        remaining = (uint32_t)c->rowXEnd[row] - (uint32_t)c->rowXStart[row];
        tile = c->rowStartOffset[row];
        do {
            const int32_t image = (int32_t)c->imageIds[tile];
            if (image >= first && image <= (int32_t)((uint32_t)first + 7u)) {
                c->terrain[tile] |= TerrainFlagGarden;
                c->propertyFlags[tile] &= 0x7fu;
                c->overlayValues[tile] = 0;
            }
            ++tile;
        } while (--remaining != 0);
    }
}
