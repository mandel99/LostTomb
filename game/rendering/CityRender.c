#include "rendering/CityRender.h"
#include "rendering/OverlayIds.h"
#include "rendering/CityGround.h"
#include "runtime/PlatformMeasureSpeed.h"

/* Reused viewport-controller C, qualified against native00430D30. */
static void *PassData(const CityRenderOperations *ops,
    enum CityRenderPass pass)
{
    return ops->passUserData[pass]!=0?ops->passUserData[pass]:ops->userData;
}

/* Publish actual viewport changes to the normalized scan descriptor. Native
 *70E440..464/48C/490 are the same geometry used by ordinary/editor viewports;
 *camera70E474/478 and rendered origin70E484 remain separate pass snapshots. */
void CityRenderSyncViewport(const CityRenderContext *c)
{
    if(c->live==NULL||c->live->scan==NULL)return;
    CityGroundScan *const s=c->live->scan;
    const CityViewportGeometry *const v=c->viewport;
    s->tileY[0]=(uint32_t)v->tileDoubleHeight;
    s->tileY[1]=(uint32_t)v->tileHeightAndHalf;
    s->tileY[2]=(uint32_t)v->tileHeight;
    s->tileY[3]=(uint32_t)v->tileHalfHeight;
    s->tileX[0]=(uint32_t)v->tileDoubleWidth;
    s->tileX[1]=(uint32_t)v->tileWidthAndHalf;
    s->tileX[2]=(uint32_t)v->tileWidth;
    s->tileX[3]=(uint32_t)v->tileHalfWidth;
    s->visibleRows=(uint32_t)v->heightTiles;
    s->visibleColumns=(uint32_t)v->widthTiles;
    s->startY=(uint32_t)v->screenY;s->startX=(uint32_t)v->screenX;
}

void CityRender(CityRenderContext *c,
    int32_t cameraX, int32_t cameraY, int32_t gridOrigin)
{
    CityRenderState *const s = c->state;
    const CityRenderOperations *const ops = c->operations;
    const CityRenderLiveBindings *const live=c->live;
    uint32_t *const targetX=live?live->cameraX:(uint32_t *)(void *)&s->cameraX;
    uint32_t *const targetY=live?live->cameraY:(uint32_t *)(void *)&s->cameraY;
    uint32_t *const targetOrigin=live?live->gridOrigin:(uint32_t *)(void *)&s->gridOrigin;
    uint32_t *const lastTick=live?live->lastAnimationTick:(uint32_t *)(void *)&s->lastAnimationTick;
    uint32_t *const advance=live?live->advanceAnimation:(uint32_t *)(void *)&s->advanceAnimation;
    uint32_t *const highlight=live?live->highlightCountdown:(uint32_t *)(void *)&s->highlightCountdown;
    int32_t *const left=live?live->clipLeft:&c->clip->left;
    int32_t *const right=live?live->clipRight:&c->clip->right;
    int32_t *const top=live?live->clipTop:&c->clip->top;
    int32_t *const bottom=live?live->clipBottom:&c->clip->bottom;
    CityRenderSyncViewport(c);
    *targetX = (uint32_t)cameraX;
    *targetY = (uint32_t)cameraY;
    *targetOrigin = (uint32_t)gridOrigin;
    *left = c->viewport->screenX;
    *right = c->viewport->screenRight;
    *top = c->viewport->screenY;
    *bottom = c->viewport->screenBottom;
    const uint32_t now = *c->currentTick;
    const uint32_t delta = now - *lastTick;
    *advance = 0;
    if ((delta & UINT32_C(0x80000000)) != 0 || delta > 60) {
        *lastTick = now;
        *advance = 1;
    }

    int32_t overlayPass = 0;
    if (*c->overlay == OverlayNone) {
        if (*c->alternateBase == 0) ops->drawBase(PassData(ops, CityPassBase));
        else ops->drawOverlayBase(PassData(ops, CityPassOverlayBase));
    } else {
        overlayPass = *c->overlay != OverlayHideCliffs && *c->alternateBase == 0;
        ops->drawOverlayBase(PassData(ops, CityPassOverlayBase));
    }
    if (overlayPass) {
        ActorWalkingNoOperation();
        ops->drawOverlayTop(PassData(ops, CityPassOverlayTop));
        ops->drawFootprint(PassData(ops, CityPassFootprint));
        ops->drawHighWalkers(PassData(ops, CityPassHighWalkers), 9999);
    } else {
        ops->drawTop(PassData(ops, CityPassTop), 0);
        ActorWalkingNoOperation();
        ops->drawFootprint(PassData(ops, CityPassFootprint));
        ops->drawHighWalkers(PassData(ops, CityPassHighWalkers), 0);
    }
    ops->drawGridValues(PassData(ops, CityPassGridValues));
    if (*highlight != 0) --*highlight;
    *left = 0;
    *right = *c->screenWidth;
    *top = 0;
    *bottom = *c->screenHeight;
}

/* Native004DDDC0 snapshots all three arguments before entering the renderer. */
void CityRenderCurrentView(CityRenderContext *c)
{
    const int32_t origin = *c->gridOrigin;
    const int32_t y = *c->savedCameraY;
    const int32_t x = *c->savedCameraX;
    CityRender(c, x, y, origin);
}

int32_t CityRenderBoundForCurrentMode(const CityRenderContext *c)
{
    if(!c||!c->viewport||!c->view||!c->gridOrigin||!c->currentTick||
       !c->overlay||!c->alternateBase||!c->screenWidth||!c->screenHeight||!c->operations)return 0;
    if(c->live) {
        const CityRenderLiveBindings *const l=c->live;
        if(!l->cameraX||!l->cameraY||!l->gridOrigin||!l->clipLeft||!l->clipRight||
           !l->clipTop||!l->clipBottom||!l->lastAnimationTick||!l->advanceAnimation||
           !l->highlightCountdown)return 0;
    } else if(!c->state||!c->clip)return 0;
    const CityRenderOperations *const o=c->operations;
    if(!o->drawFootprint||!o->drawHighWalkers||!o->drawGridValues)return 0;
    if(*c->overlay==OverlayNone&&*c->alternateBase==0)return o->drawBase&&o->drawTop;
    if(!o->drawOverlayBase)return 0;
    if(*c->overlay!=OverlayNone&&*c->overlay!=OverlayHideCliffs&&*c->alternateBase==0)return o->drawOverlayTop!=0;
    return o->drawTop!=0;
}
