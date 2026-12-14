#pragma once

#include "runtime/CityView.h"

typedef struct CityRenderClip {
    int32_t left, right, top, bottom;
} CityRenderClip;

typedef struct CityRenderState {
    int32_t cameraX, cameraY, gridOrigin;
    uint32_t lastAnimationTick;
    uint32_t advanceAnimation;
    uint32_t highlightCountdown;
} CityRenderState;

/* Borrow actual scan/clip/animation owners in a live host. Standalone state
 * and clip records are used only without this view. */
typedef struct CityRenderLiveBindings {
    uint32_t *cameraX,*cameraY,*gridOrigin; /*0x0070E478/474/484*/
    int32_t *clipLeft,*clipRight,*clipTop,*clipBottom; /*0x00D3B55C/558/554/550*/
    uint32_t *lastAnimationTick,*advanceAnimation,*highlightCountdown; /*0x0070E3C0/C4,0x00775610*/
    struct CityGroundScan *scan; /*normalized view of live viewport scalars*/
} CityRenderLiveBindings;

enum CityRenderPass {
    CityPassBase, CityPassOverlayBase,
    CityPassTop, CityPassOverlayTop,
    CityPassFootprint, CityPassHighWalkers,
    CityPassGridValues, CityPassCount
};

typedef struct CityRenderOperations {
    void *userData;
    void (*drawBase)(void *userData);             /* 00430EF0 */
    void (*drawOverlayBase)(void *userData);     /* 004316F0 */
    void (*drawTop)(void *userData, int32_t mode); /* 00436B60 */
    void (*drawOverlayTop)(void *userData);      /* 00439F10 */
    void (*drawFootprint)(void *userData);        /* 0043B630 */
    void (*drawHighWalkers)(void *userData, int32_t mode); /* 00439740 */
    void (*drawGridValues)(void *userData);      /* 0043E300 */
    /* Null entries retain the shared context. */
    void *passUserData[CityPassCount];
} CityRenderOperations;

typedef struct CityRenderContext {
    CityRenderState *state;
    CityRenderClip *clip;
    const CityViewportGeometry *viewport;
    const CityViewState *view;
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    /* The saved camera the current-view entry renders from. */
    const int32_t *savedCameraX; /* 0x00BCA2BC */
    const int32_t *savedCameraY; /* 0x00BCA2C0 */
    const uint32_t *currentTick; /* 0x00E92E0C */
    const int32_t *overlay; /* 0x00E94E0C */
    const uint8_t *alternateBase; /* native 0x006DE515; keep its exact byte test */
    const int32_t *screenWidth, *screenHeight; /* 0x00E38DB0/E38DAC */
    const CityRenderOperations *operations;
    const CityRenderLiveBindings *live;
} CityRenderContext;

/* Complete native00430D30/004DDDC0 controllers. Rendering endpoints must be
 * supplied by their C owners; these entrypoints do not supply missing passes. */
void CityRender(CityRenderContext *context,
    int32_t cameraX, int32_t cameraY, int32_t gridOrigin);
void CityRenderCurrentView(CityRenderContext *context);
/* Require every genuine pass reached by the current Native branch. */
int32_t CityRenderBoundForCurrentMode(const CityRenderContext *);
void CityRenderSyncViewport(const CityRenderContext *);
