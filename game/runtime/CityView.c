#include "runtime/CityView.h"

#include <stddef.h>
#include "map/OrientationIds.h"

enum {
    CityInvalidTileOffsetBias = 0x0fff0000,
    CityValidImageGridMinimum = 6,
    CityProjectionMaximumX =
        CityProjectionWidth - 1,
    CityProjectionMaximumY =
        CityProjectionHeight - 1,
    CityProjectionCenterX = 228,
    CityProjectionCenterY = 115
};

typedef struct ProjectionTraversal {
    int32_t projectedXStart;
    int32_t projectedXRowStep;
    int32_t projectedXColumnStep;
    int32_t doubledYStart;
    int32_t doubledYRowStep;
    int32_t doubledYColumnStep;
} ProjectionTraversal;

static size_t ProjectionIndex(int32_t x, int32_t y)
{
    return (size_t)x * CityProjectionHeight + (size_t)y;
}

static int32_t WrappedAddI32(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static int32_t WrappedSubI32(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left - (uint32_t)right);
}

static int LocalMapGridIsInside(const CityMapBounds *bounds,
                              int32_t x, int32_t y)
{
    if (x > bounds->centerX) {
        if (y <= bounds->centerY) {
            return x - y <= bounds->maximumX - bounds->centerY;
        }
        return x + y <= bounds->maximumX + 1 + bounds->centerY;
    }
    if (y <= bounds->centerY) {
        return x + y >= bounds->minimumX + bounds->centerY;
    }
    return x - y >= bounds->centerX - bounds->maximumY;
}

static ProjectionTraversal LocalProjectionTraversal(int32_t orientation)
{
    ProjectionTraversal traversal;
    if (orientation == OrientationTop) {
        traversal.projectedXStart = 1;
        traversal.projectedXRowStep = 1;
        traversal.projectedXColumnStep = 1;
        traversal.doubledYStart = 230;
        traversal.doubledYRowStep = -1;
        traversal.doubledYColumnStep = 1;
    } else if (orientation == OrientationRight) {
        traversal.projectedXStart = 230;
        traversal.projectedXRowStep = 1;
        traversal.projectedXColumnStep = -1;
        traversal.doubledYStart = 1;
        traversal.doubledYRowStep = 1;
        traversal.doubledYColumnStep = 1;
    } else if (orientation == OrientationBottom) {
        traversal.projectedXStart = 455;
        traversal.projectedXRowStep = -1;
        traversal.projectedXColumnStep = -1;
        traversal.doubledYStart = 230;
        traversal.doubledYRowStep = 1;
        traversal.doubledYColumnStep = -1;
    } else {
        traversal.projectedXStart = 230;
        traversal.projectedXRowStep = -1;
        traversal.projectedXColumnStep = 1;
        traversal.doubledYStart = 455;
        traversal.doubledYRowStep = -1;
        traversal.doubledYColumnStep = -1;
    }
    return traversal;
}

void CityViewSetViewport(CityViewState *state,
                                    int32_t mapWidth, int32_t mapHeight,
                                    int32_t screenX, int32_t screenY,
                                    int32_t widthTiles,
                                    int32_t heightTiles,
                                    int32_t tileWidth,
                                    int32_t tileHeight)
{
    CityViewportGeometry *const viewport = state->viewport;
    viewport->mapWidth = mapWidth;
    viewport->mapHeight = mapHeight;
    viewport->screenX = screenX;
    viewport->screenLeft = screenX;
    viewport->screenY = screenY;
    viewport->screenTop = screenY;
    viewport->widthTiles = widthTiles;
    viewport->heightTiles = heightTiles;
    viewport->maximumCameraX = mapWidth - widthTiles;
    viewport->screenRight =
        (tileWidth + 2) * widthTiles - 2 + screenX;
    viewport->screenBottom =
        (heightTiles - 1) * (tileHeight / 2) + screenY;
    viewport->tileWidth = tileWidth;
    viewport->tileHalfWidth = tileWidth / 2;
    viewport->tileWidthAndHalf = tileWidth + tileWidth / 2;
    viewport->tileDoubleWidth = tileWidth * 2;
    viewport->tileHeight = tileHeight;
    viewport->tileHalfHeight = tileHeight / 2;
    viewport->tileHeightAndHalf = tileHeight + tileHeight / 2;
    viewport->tileDoubleHeight = tileHeight * 2;
    *(state->renderedCameraX != NULL ? state->renderedCameraX : state->cameraX) =
        mapWidth / 2;
    *(state->renderedCameraY != NULL ? state->renderedCameraY : state->cameraY) =
        mapHeight;
}

void CityViewProjectionReset(CityViewContext *context)
{
    CityProjectionLookup *const projection = context->projection;
    const int32_t invalidTileOffset = context->invalidTileOffsetSeed +
        CityInvalidTileOffsetBias;
    for (size_t i = 0; i < CityProjectionCellCount; ++i) {
        projection->cells[i] = invalidTileOffset;
    }
    /* 00430480 stores the extents maximum first; 00430530 reorders them. */
    projection->projectedMaximumY = CityProjectionMaximumY;
    projection->projectedMaximumX = CityProjectionMaximumX;
    projection->projectedMinimumY = 0;
    projection->projectedMinimumX = 0;
}

void CityViewCalculateLookup(CityViewContext *context,
                                        int32_t orientation)
{
    CityProjectionLookup *const projection = context->projection;
    const ProjectionTraversal traversal =
        LocalProjectionTraversal(orientation);

    CityViewProjectionReset(context);
    projection->mapWidth = CityMapWidth;
    projection->mapHeight = CityMapHeight;
    projection->mapOriginX = 0;
    projection->mapOriginY = 0;
    projection->orientation = orientation;
    projection->projectedMinimumY = CityProjectionMaximumY;
    projection->projectedMinimumX = CityProjectionMaximumX;
    projection->projectedMaximumY = 0;
    projection->projectedMaximumX = 0;

    int32_t gridOffset = 0;
    int32_t rowProjectedX = traversal.projectedXStart;
    int32_t rowDoubledY = traversal.doubledYStart;
    for (int32_t row = 0; row < CityMapHeight; ++row) {
        int32_t projectedX = rowProjectedX;
        int32_t doubledY = rowDoubledY;
        for (int32_t column = 0; column < CityMapWidth;
             ++column, ++gridOffset) {
            const int32_t projectedY = doubledY / 2;
            const int insideProjection = projectedX >= 0 &&
                projectedY >= 0 &&
                projectedX < CityProjectionWidth &&
                projectedY < CityProjectionHeight;
            if (context->mapImageGrid[gridOffset] <
                CityValidImageGridMinimum) {
                if (insideProjection) {
                    projection->cells[ProjectionIndex(
                        projectedX, projectedY)] =
                        context->invalidTileOffsetSeed +
                        CityInvalidTileOffsetBias;
                }
            } else {
                if (projectedY <= projection->projectedMinimumY) {
                    projection->projectedMinimumY = projectedY;
                }
                if (projectedX <= projection->projectedMinimumX) {
                    projection->projectedMinimumX = projectedX;
                }
                if (projectedY >= projection->projectedMaximumY) {
                    projection->projectedMaximumY = projectedY;
                }
                if (projectedX >= projection->projectedMaximumX) {
                    projection->projectedMaximumX = projectedX;
                }
                if (insideProjection) {
                    projection->cells[ProjectionIndex(
                        projectedX, projectedY)] = gridOffset;
                }
            }
            projectedX += traversal.projectedXColumnStep;
            doubledY += traversal.doubledYColumnStep;
        }
        rowProjectedX += traversal.projectedXRowStep;
        rowDoubledY += traversal.doubledYRowStep;
    }
}

/* Complete native 004F0AB0 view-grid inverse. The original map starts are
 * reset to zero by 004F0400 before this helper can be used. */
void CityViewTileFromScreen(
    const int32_t *orientation,const int32_t *mapOriginX,
    const int32_t *mapOriginY,int32_t x,int32_t y,
    int32_t *row,int32_t *column)
{
    int32_t cx,cy,a,b,d,e;
    switch(*orientation){
    case OrientationTop:cy=230;cx=*mapOriginY*2+1;a=-1;b=1;d=1;e=1;break;
    case OrientationRight:cx=230;cy=*mapOriginX*2+1;a=1;b=-1;d=1;e=1;break;
    case OrientationBottom:cy=230;cx=455-*mapOriginY*2;a=1;b=-1;d=-1;e=-1;break;
    default:cx=230;cy=455-*mapOriginY*2;a=-1;b=1;d=-1;e=-1;break;
    }
    const int32_t c=((y-cy)*d-(x-cx)*a)/(e*d-a*b);
    *column=c;*row=(x-c*b-cx)/d;
}

/* Complete native 004F0BA0 tile projection over the live viewport lookup. */
void CityViewTileToPixel(const CityViewState *s,
    const CityProjectionLookup *p,const CityMapBounds *bounds,
    int32_t x,int32_t y,int32_t *px,int32_t *py)
{
    int32_t value=p->cells[(size_t)*s->cameraY*CityProjectionHeight+
        (size_t)*s->cameraX],row,column;
    if(value<INT32_C(0x0fff0000)){column=value%CityMapWidth;row=value/CityMapWidth;}
    else CityViewTileFromScreen(s->orientation,&p->mapOriginX,
        &p->mapOriginY,*s->cameraY,*s->cameraX*2+1,&row,&column);
    y=bounds->minimumY-row+y;x=bounds->minimumX-column+x;
    const int32_t halfWidth=s->viewport->tileHalfWidth+1;
    switch(*s->orientation){ /* view orientation, not the lookup copy */
    case OrientationTop:*px=(x-y)*halfWidth+s->viewport->screenX;*py=(x+y-1)*s->viewport->tileHalfHeight+s->viewport->screenY;break;
    case OrientationRight:*px=(x+y)*halfWidth+s->viewport->screenX;*py=(y-x-1)*s->viewport->tileHalfHeight+s->viewport->screenY;break;
    case OrientationBottom:*px=(y-x)*halfWidth+s->viewport->screenX;*py=s->viewport->screenY-(x+y+1)*s->viewport->tileHalfHeight;break;
    case OrientationLeft:*px=s->viewport->screenX-(x+y)*halfWidth;*py=(x-y-1)*s->viewport->tileHalfHeight+s->viewport->screenY;break;
    default:return;
    }
}

/* Complete C translation of Pharaoh.exe 0x0043E670. */
void MinimapCalculateProjectionOrigin(
    const CityViewState *state,
    const CityProjectionLookup *projection,
    int32_t width, int32_t height,
    int32_t *originX, int32_t *originY)
{
    const int32_t roomX = WrappedSubI32(WrappedSubI32(
        projection->projectedMaximumY,
        projection->projectedMinimumY), width);
    const int32_t roomY = WrappedSubI32(WrappedSubI32(
        projection->projectedMaximumX,
        projection->projectedMinimumX), height);
    int32_t chosenX = WrappedSubI32(
        CityProjectionHeight, width) / 2;
    int32_t chosenY = WrappedSubI32(
        CityProjectionWidth, height) / 2;

    if (WrappedAddI32(roomX, 1) > 0) {
        chosenX = WrappedAddI32(WrappedSubI32(
            state->viewport->widthTiles / 2, width / 2),
            *state->cameraX);
        if (chosenX < projection->projectedMinimumY) {
            chosenX = projection->projectedMinimumY;
        } else {
            const int32_t maximumX = WrappedSubI32(
                projection->projectedMaximumY, width);
            if (chosenX > maximumX) {
                chosenX = maximumX;
            }
        }
    }

    if (WrappedAddI32(roomY, 1) > 0) {
        chosenY = WrappedAddI32(WrappedSubI32(
            state->viewport->heightTiles / 2, height / 2),
            *state->cameraY);
        if (chosenY < projection->projectedMinimumX) {
            chosenY = projection->projectedMinimumX;
        } else {
            const int32_t maximumY = WrappedSubI32(
                projection->projectedMaximumX, height);
            if (chosenY > maximumY) {
                chosenY = maximumY;
            }
        }
    }

    *originX = chosenX;
    *originY = (int32_t)((uint32_t)chosenY & 0x0000fffeu);
}

int32_t CityViewGetViewportWidthTiles(
    const CityViewState *state)
{
    return state->viewport->widthTiles;
}

int32_t CityViewGetViewportHeightTiles(
    const CityViewState *state)
{
    return state->viewport->heightTiles;
}

int32_t CityViewWidthTiles(const CityViewState *state)
{
    return CityViewGetViewportWidthTiles(state);
}

/* Complete C translation of Pharaoh.exe 0x00430CC0. */
int32_t CityViewGetViewportWidthPixels(
    const CityViewState *state)
{
    return (state->viewport->tileWidth + 2) *
        state->viewport->widthTiles;
}

/* Complete C translation of Pharaoh.exe 0x004304C0. */
void CityViewGridOffsetToXyView(
    const CityProjectionLookup *projection, int32_t gridOffset,
    int32_t *viewX, int32_t *viewY)
{
    int32_t projectedX, projectedY;
    *viewX = 0;
    *viewY = 0;
    for (projectedX = 0;
         projectedX < CityProjectionWidth; ++projectedX) {
        for (projectedY = 0;
             projectedY < CityProjectionHeight; ++projectedY) {
            const int32_t value = projection->cells[
                ProjectionIndex(projectedX, projectedY)];
            if ((uint32_t)value < UINT32_C(0x0fff0000) &&
                value == gridOffset) {
                *viewX = projectedY;
                *viewY = projectedX;
                return;
            }
        }
    }
}

static int32_t LocalCityViewPixelsToGridOffset(
    const CityViewState *state,
    const CityProjectionLookup *projection,
    CityPixelHit *hit, int32_t x, int32_t y)
{
    const CityViewportGeometry *viewport = state->viewport;
    uint32_t wideColumn;
    uint32_t rowParity;
    uint32_t combinedParity;
    int32_t yRemainder;
    int32_t xHalfRemainder;
    if (x < viewport->screenX ||
        x >= (viewport->tileWidth + 2) * viewport->widthTiles +
            viewport->screenX ||
        y < viewport->screenY ||
        y >= viewport->tileHalfHeight * viewport->heightTiles +
            viewport->screenY) return 0;

    hit->projectedRow =
        (y - viewport->screenY) / viewport->tileHalfHeight;
    wideColumn = (uint32_t)((x - viewport->screenX) /
        (viewport->tileHalfWidth + 1));
    rowParity = (uint32_t)hit->projectedRow & 1u;
    combinedParity = ((uint32_t)hit->projectedRow + wideColumn) & 1u;
    yRemainder = (y - viewport->screenY) % viewport->tileHalfHeight;
    xHalfRemainder = ((x - viewport->screenX) %
        (viewport->tileHalfWidth + 1)) / 2;
    hit->projectedColumn = (int32_t)wideColumn / 2;

    if (combinedParity == 0u) {
        if (xHalfRemainder < yRemainder) {
            ++hit->projectedRow;
        } else if ((wideColumn & 1u) != 0u && rowParity != 0u) {
            ++hit->projectedColumn;
        }
    } else if (yRemainder + xHalfRemainder >=
        viewport->tileHalfHeight - 1) {
        ++hit->projectedRow;
        if ((wideColumn & 1u) != 0u && rowParity == 0u)
            ++hit->projectedColumn;
    }

    hit->gridOffset = projection->cells[ProjectionIndex(
        *state->cameraY + hit->projectedRow,
        *state->cameraX + hit->projectedColumn)];
    if (hit->gridOffset >= INT32_C(0x0fff0000)) return 0;

    hit->verticalEdge = 0;
    hit->horizontalEdge = 0;
    if (hit->projectedRow == 0) hit->verticalEdge = 2;
    else if (viewport->heightTiles <= hit->projectedRow)
        hit->verticalEdge = 1;
    if ((hit->projectedRow & 1) != 0) {
        if (hit->projectedColumn == 0) hit->horizontalEdge = 2;
        else if (viewport->widthTiles <= hit->projectedColumn)
            hit->horizontalEdge = 1;
    }
    return hit->gridOffset;
}

/* Complete C translation of Pharaoh.exe 0x00430960. */
int32_t CityViewPixelsToGridOffset(
    const CityViewState *state,
    const CityProjectionLookup *projection,
    CityPixelHit *hit, int32_t x, int32_t y)
{
    return LocalCityViewPixelsToGridOffset(state, projection, hit, x, y);
}

/* Complete C translation of Pharaoh.exe 0x00430790. */
int32_t CityViewMouseToGridOffset(
    const CityViewState *state,
    const CityProjectionLookup *projection,
    CityPixelHit *hit, int32_t mouseX, int32_t mouseY)
{
    return LocalCityViewPixelsToGridOffset(
        state, projection, hit, mouseX, mouseY);
}

int32_t CityViewHeightTiles(const CityViewState *state)
{
    return CityViewGetViewportHeightTiles(state);
}

int32_t CityViewGridOffsetIsOutsideMap(
    const CityViewContext *context, int32_t gridOffset)
{
    const int32_t x = gridOffset % CityMapWidth;
    const int32_t y = gridOffset / CityMapWidth;
    return !LocalMapGridIsInside(context->mapBounds, x, y);
}

static void SetStandardViewport(CityViewContext *context,
                                  int32_t widthTiles,
                                  int32_t heightTiles)
{
    CityViewSetViewport(context->state,
        CityMapWidth, CityMapHeight,
        0, CityViewTop, widthTiles, heightTiles,
        CityTileWidth, CityTileHeight);
}

void CityViewSetViewportWithoutSidebar(
    CityViewContext *context)
{
    if (context->screenWidth == 640) {
        SetStandardViewport(context, 10, 31);
    } else if (context->screenWidth == 800) {
        SetStandardViewport(context, 12, 39);
    } else if (context->screenWidth == 1024) {
        SetStandardViewport(context, 16, 50);
    } else {
        SetStandardViewport(context, 8, 31);
    }
}

void CityViewSetViewportWithSidebar(
    CityViewContext *context)
{
    if (context->screenWidth == 800) {
        SetStandardViewport(context, 10, 39);
    } else if (context->screenWidth == 1024) {
        SetStandardViewport(context, 14, 50);
    } else {
        SetStandardViewport(context, 8, 31);
    }
}

void CityViewSetEditorViewport(CityViewContext *context)
{
    SetStandardViewport(context, 5, 15);
}

void CityViewCalculateMapBounds(CityViewContext *context)
{
    CityViewState *const state = context->state;
    const int32_t *const cells = context->projection->cells;
    int32_t scan = 0;

    while (scan < CityProjectionMaximumY &&
           CityViewGridOffsetIsOutsideMap(context,
               cells[ProjectionIndex(CityProjectionCenterX,
                                      scan)])) {
        ++scan;
    }
    *state->visibleMinimumX = scan + 1;

    scan = CityProjectionMaximumY;
    while (scan > 0 &&
           CityViewGridOffsetIsOutsideMap(context,
               cells[ProjectionIndex(CityProjectionCenterX,
                                      scan)])) {
        --scan;
    }
    *state->visibleMaximumX = scan - 1;

    scan = 0;
    while (scan < CityMapHeight &&
           CityViewGridOffsetIsOutsideMap(context,
               cells[ProjectionIndex(scan * 2,
                   CityProjectionCenterY)])) {
        ++scan;
    }
    /* 004DDF90 keeps only the low WORD of the even rows. */
    *state->visibleMinimumY = (scan * 2 + 1) & 0xFFFE;

    scan = CityMapHeight - 1;
    while (scan > 0 &&
           CityViewGridOffsetIsOutsideMap(context,
               cells[ProjectionIndex(scan * 2,
                   CityProjectionCenterY)])) {
        --scan;
    }
    *state->visibleMaximumY = (scan * 2 - 1) & 0xFFFE;
}

void CityViewCheckCameraBoundaries(CityViewContext *context)
{
    CityViewState *const state = context->state;
    int32_t minimumX = *state->visibleMinimumX;
    int32_t minimumY = *state->visibleMinimumY;
    int32_t maximumX = *state->visibleMaximumX;
    int32_t maximumY = *state->visibleMaximumY;
    int changed = 0;

    /* Historic member name; native reads the editor flag605A3C. */
    if (context->debugExtraCameraBoundsEnabled != 0 &&
        *context->event54SuppressFlood == 1) {
        minimumX = WrappedAddI32(minimumX, -2);
        minimumY = WrappedAddI32(minimumY, -5);
        maximumX = WrappedAddI32(maximumX, 3);
        maximumY = WrappedAddI32(maximumY, 5);
    }
    if (*state->cameraX < minimumX) {
        *state->cameraX = minimumX;
        changed = 1;
    }
    if (*state->cameraY < minimumY) {
        *state->cameraY = minimumY;
        changed = 1;
    }
    if (WrappedAddI32(CityViewGetViewportWidthTiles(state),
        *state->cameraX) > maximumX) {
        *state->cameraX = WrappedSubI32(maximumX,
            CityViewGetViewportWidthTiles(state));
        changed = 1;
    }
    const int32_t height = CityViewGetViewportHeightTiles(state);
    int32_t cameraY = *state->cameraY; /* native reload follows the getter */
    if (WrappedAddI32(height, cameraY) > maximumY) {
        cameraY = WrappedSubI32(maximumY,
            CityViewGetViewportHeightTiles(state));
        changed = 1;
    }
    if (changed && *context->event54SuppressFlood == 1) {
        *state->redrawRequested = 1; /* native BYTE E38DCA */
    }
    *state->cameraY = (int32_t)((uint32_t)cameraY & UINT32_C(0xFFFE));
}

/* Complete C translation of Pharaoh.exe 0x0043D010. */
int32_t CityViewRelativeDirection(
    int32_t direction, int32_t orientation)
{
    direction = (int32_t)((uint32_t)direction - (uint32_t)orientation);
    if (direction < 0)
        direction = (int32_t)((uint32_t)direction + 8u);
    return direction / 2;
}
