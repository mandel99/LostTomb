#include "runtime/CameraScroll.h"
#include "core/StaticObjects.h"
#include "walker/WalkerMotionIds.h"

static int32_t Add(int32_t a,int32_t b)
{
    const uint32_t bits=(uint32_t)a+(uint32_t)b;
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}

/* Reuse of the complete old mixed Unit01771 algorithm, with native cells
   relocated to typed live inputs. No absolute-address or instruction model. */
int32_t CameraScrollDirection(const CameraScrollInput *c)
{
    if(CityScrollTickGatePoll(c->lastReadyTick,
        *c->scrollSpeed,c->clock)==0) return 8;
    const int32_t x=*c->cursorX;
    int west=x<1;
    *c->requested=(uint32_t)west;
    int east=x>=Add(*c->screenWidth,-1);
    if(east) *c->requested=1;
    const int32_t y=*c->cursorY;
    int north=y<1;
    if(north) *c->requested=1;
    int south=y>=Add(*c->screenHeight,-1);
    if(south) *c->requested=1;
    if(*c->west!=0) {west=1;*c->requested=1;}
    if(*c->east!=0) {east=1;*c->requested=1;}
    if(*c->north!=0) {north=1;*c->requested=1;}
    if(*c->south!=0) {south=1;*c->requested=1;}
    *c->east=0;*c->west=0;*c->south=0;*c->north=0;
    if(west) {
        if(north) return 7;
        if(south) return 5;
    }
    if(east) {
        if(north) {
            *c->east=0;*c->west=0;*c->south=0;*c->north=0;
            return 1;
        }
        if(south) return 3;
    }
    if(west) return 6;
    if(north) return 0;
    if(south) return 4;
    return east?2:8;
}

/* Complete old mixed Unit01879 control, using the actual C children. */
void CameraScrollApply(const CameraScrollContext *c,int32_t direction)
{
    const int32_t step=*c->largeVerticalStep!=0?4:1;
    if(direction==WalkerDirectionArrived) return;
    CityViewState *const s=c->view->state;
    switch(direction) {
    case WalkerDirectionTop:*s->cameraY=Add(*s->cameraY,-step);break;
    case WalkerDirectionTopRight:*s->cameraY=Add(*s->cameraY,-step);*s->cameraX=Add(*s->cameraX,1);break;
    case WalkerDirectionRight:*s->cameraX=Add(*s->cameraX,1);break;
    case WalkerDirectionBottomRight:*s->cameraY=Add(*s->cameraY,step);*s->cameraX=Add(*s->cameraX,1);break;
    case WalkerDirectionBottom:*s->cameraY=Add(*s->cameraY,step);break;
    case WalkerDirectionBottomLeft:*s->cameraY=Add(*s->cameraY,step);*s->cameraX=Add(*s->cameraX,-1);break;
    case WalkerDirectionLeft:*s->cameraX=Add(*s->cameraX,-1);break;
    case WalkerDirectionTopLeft:*s->cameraY=Add(*s->cameraY,-step);*s->cameraX=Add(*s->cameraX,-1);break;
    }
    NativeServiceRecordsDecay0041d6f0(c->decayRecords);
    CityViewCheckCameraBoundaries(c->view);
}
