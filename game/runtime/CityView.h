#pragma once

#include <stddef.h>
#include <stdint.h>
#include "map/GridGeometry.h"

enum {
    CityMapWidth = 228,
    CityMapHeight = 228,
    CityMapCellCount =
        CityMapWidth * CityMapHeight,
    CityProjectionWidth = 457,
    CityProjectionHeight = 231,
    CityProjectionCellCount =
        CityProjectionWidth * CityProjectionHeight,
    CityTileWidth = 58,
    CityTileHeight = 30,
    CityViewTop = 30
};

/* Native viewport block 0x0070E430..0x0070E493 in its original order.
 * 004303A0 stores the screen origin twice: the left/top rectangle copies and
 * the screenX/screenY pair the pixel queries read. */
typedef struct CityViewportGeometry {
    int32_t screenBottom;        /* 0x0070E430 */
    int32_t screenTop;           /* 0x0070E434 */
    int32_t screenRight;         /* 0x0070E438 */
    int32_t screenLeft;          /* 0x0070E43C */
    int32_t tileDoubleHeight;   /* 0x0070E440 */
    int32_t tileHeightAndHalf; /* 0x0070E444 */
    int32_t tileHeight;          /* 0x0070E448 */
    int32_t tileHalfHeight;     /* 0x0070E44C */
    int32_t tileDoubleWidth;    /* 0x0070E450 */
    int32_t tileWidthAndHalf;  /* 0x0070E454 */
    int32_t tileWidth;           /* 0x0070E458 */
    int32_t tileHalfWidth;      /* 0x0070E45C */
    int32_t heightTiles;         /* 0x0070E460 */
    int32_t widthTiles;          /* 0x0070E464 */
    int32_t maximumCameraX;     /* 0x0070E468 */
    int32_t mapHeight;           /* 0x0070E46C */
    int32_t mapWidth;            /* 0x0070E470 */
    int32_t renderedCameraY;    /* 0x0070E474 */
    int32_t renderedCameraX;    /* 0x0070E478 */
    int32_t scanRow;             /* 0x0070E47C */
    int32_t scanColumn;          /* 0x0070E480 */
    int32_t gridOrigin;          /* 0x0070E484 */
    int32_t scanTile;            /* 0x0070E488 */
    int32_t screenY;             /* 0x0070E48C */
    int32_t screenX;             /* 0x0070E490 */
} CityViewportGeometry;
_Static_assert(sizeof(CityViewportGeometry) == 0x64,
    "native viewport block 0x0070E430..0x0070E493");

/* Native projection block 0x0070E40C: lookup header, viewport, then the
 * 457x231 cell table at 0x0070E494. The extents are stored maximum first. */
typedef struct CityProjectionLookup {
    int32_t mapWidth;            /* 0x0070E40C */
    int32_t mapHeight;           /* 0x0070E410 */
    int32_t mapOriginX;         /* 0x0070E414 */
    int32_t mapOriginY;         /* 0x0070E418 */
    int32_t orientation;          /* 0x0070E41C */
    int32_t projectedMaximumX;  /* 0x0070E420 */
    int32_t projectedMaximumY;  /* 0x0070E424 */
    int32_t projectedMinimumX;  /* 0x0070E428 */
    int32_t projectedMinimumY;  /* 0x0070E42C */
    CityViewportGeometry viewport; /* 0x0070E430 */
    int32_t cells[CityProjectionCellCount]; /* 0x0070E494 */
} CityProjectionLookup;
_Static_assert(offsetof(CityProjectionLookup, viewport) == 0x24 &&
    offsetof(CityProjectionLookup, cells) == 0x88,
    "native projection block 0x0070E40C");

/* The view state points at the native globals. The camera is the rendered
 * camera the queries read; 004DE080 clamps the saved camera BCA2BC/BCA2C0. */
typedef struct CityViewState {
    CityViewportGeometry *viewport; /* 0x0070E430 */
    int32_t *visibleMinimumX;   /* 0x00E94DD0 */
    int32_t *visibleMinimumY;   /* 0x00E94DC8 */
    int32_t *visibleMaximumX;   /* 0x00E94DCC */
    int32_t *visibleMaximumY;   /* 0x00E94DC4 */
    int32_t *cameraX;            /* 0x0070E478 */
    int32_t *cameraY;            /* 0x0070E474 */
    uint8_t *redrawRequested;    /* 0x00E38DCA */
    const int32_t *orientation;   /* 0x00BCA2E0 */
    /* 0x0070E478/0x0070E474 when cameraX/cameraY hold the saved camera
       0x00BCA2BC/0x00BCA2C0: 004303A0 resets only these. NULL: cameraX/y. */
    int32_t *renderedCameraX;   /* 0x0070E478 */
    int32_t *renderedCameraY;   /* 0x0070E474 */
} CityViewState;

typedef struct CityViewContext {
    CityViewState *state;
    CityProjectionLookup *projection; /* 0x0070E40C */
    const int32_t *mapImageGrid;         /* 0x00B7482C */
    const CityMapBounds *mapBounds; /* 0x00BCA2E8 */
    int32_t invalidTileOffsetSeed;      /* 0x00F56B44: ImageGroupMapEdge first image */
    int32_t screenWidth;                  /* 0x00E38DB0 */
    int32_t debugExtraCameraBoundsEnabled; /* 0x006FDC50 */
    const int32_t *event54SuppressFlood; /* historic name: the editor DWORD 0x00605A3C */
    uint32_t *scrollRequested;            /* 0x00E38DCC camera-scroll request */
} CityViewContext;

typedef struct CityPixelHit {
    int32_t gridOffset;
    int32_t verticalEdge;
    int32_t horizontalEdge;
    int32_t projectedRow;
    int32_t projectedColumn;
} CityPixelHit;

void CityViewSetViewport(CityViewState *state,
                                    int32_t mapWidth, int32_t mapHeight,
                                    int32_t screenX, int32_t screenY,
                                    int32_t widthTiles,
                                    int32_t heightTiles,
                                    int32_t tileWidth,
                                    int32_t tileHeight);
void CityViewProjectionReset(CityViewContext *context);
void CityViewCalculateLookup(CityViewContext *context,
                                        int32_t orientation);
int32_t CityViewGetViewportWidthTiles(
    const CityViewState *state);
int32_t CityViewGetViewportHeightTiles(
    const CityViewState *state);
int32_t CityViewWidthTiles(const CityViewState *state);
int32_t CityViewHeightTiles(const CityViewState *state);
int32_t CityViewGridOffsetIsOutsideMap(
    const CityViewContext *context, int32_t gridOffset);
void CityViewSetViewportWithoutSidebar(
    CityViewContext *context);
void CityViewSetViewportWithSidebar(
    CityViewContext *context);
void CityViewSetEditorViewport(CityViewContext *context);
void CityViewCalculateMapBounds(CityViewContext *context);
void CityViewCheckCameraBoundaries(CityViewContext *context);
int32_t CityViewRelativeDirection(
    int32_t direction, int32_t orientation);
int32_t CityViewGetViewportWidthPixels(
    const CityViewState *state);
void CityViewGridOffsetToXyView(
    const CityProjectionLookup *projection, int32_t gridOffset,
    int32_t *viewX, int32_t *viewY);
int32_t CityViewPixelsToGridOffset(
    const CityViewState *state,
    const CityProjectionLookup *projection,
    CityPixelHit *hit, int32_t x, int32_t y);
int32_t CityViewMouseToGridOffset(
    const CityViewState *state,
    const CityProjectionLookup *projection,
    CityPixelHit *hit, int32_t mouseX, int32_t mouseY);
void MinimapCalculateProjectionOrigin(
    const CityViewState *state,
    const CityProjectionLookup *projection,
    int32_t width, int32_t height,
    int32_t *originX, int32_t *originY);
void CityViewTileFromScreen(
    const int32_t *orientation /* 0x00BCA2E0 */,
    const int32_t *mapOriginX /* 0x0070E414 */,
    const int32_t *mapOriginY /* 0x0070E418 */,
    int32_t x,int32_t y,int32_t *row,int32_t *column); /* 004F0AB0 */
void CityViewTileToPixel(
    const CityViewState *state,
    const CityProjectionLookup *projection,
    const CityMapBounds *bounds,int32_t x,int32_t y,
    int32_t *pixelX,int32_t *pixelY); /* 004F0BA0 */
