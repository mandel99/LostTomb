#include "walker/Sound.h"
#include "core/X87Numeric.h"

#if !defined(_MSC_VER) || !defined(_M_IX86)
#error Native inherited x87 evaluation requires MSVC Win32.
#endif

/* Immutable remap at53B614, restricted by the native unsigned0..90 guard. */
static int OffscreenSound(uint8_t kind)
{
    switch(kind){
    case 11:case 12:case 13:case 43:case 44:case 45:case 54:case 55:
    case 56:case 77:case 78:case 92:case 93:case 99:case 100:case 101:return 1;
    default:return 0;
    }
}

static int32_t PanPosition(int32_t width,int32_t x)
{
    const float span=128.0f;
    Float80 product;
    int32_t result;
    __asm {
        fild width
        fdivr dword ptr span
        fild x
        fmul st(0),st(1)
        lea eax,product
        fstp tbyte ptr [eax]
    }
    result=(int32_t)X87Truncate80(&product);
    /* Native leaves the width ratio live until after the truncation call. */
    __asm { fstp st(0) }
    return result;
}

int32_t WalkerSoundPanPosition(int32_t width,int32_t x)
{
    return PanPosition(width,x);
}

/* Reuse current/old ActorSound.c. Preserve live global read timing and the
 * real incoming coordinate slots: native tileToPixel may leave them alone. */
void WalkerSoundPlay(const WalkerSoundContext *c,
    int32_t walkerId,int32_t sound,int32_t variant)
{
    int32_t width,height,fullscreen,x=sound,y=walkerId,sample,volume;
    int quiet=0;
    if(!*c->enabled||sound>=33||variant>=5||!*c->effectsEnabled)return;
    fullscreen=*c->fullscreen;
    width=*c->fullscreenWidth;
    if(!fullscreen)width=*c->windowWidth;
    height=*c->screenHeight;
    CityViewTileToPixel(c->cityView,c->projection,c->mapBounds,
        c->walkers[walkerId].x,c->walkers[walkerId].y,&x,&y);
    if(x<0||y<0||x>width||y>height){
        if(!OffscreenSound(c->walkers[walkerId].type))return;
        quiet=1;
    }
    sample=c->sampleIds[(int32_t)((uint32_t)sound*5u+(uint32_t)variant)];
    if(sample<=-1)return;
    width=*c->fullscreen?*c->fullscreenWidth:*c->windowWidth;
    c->request->pan=PanPosition(width,x);
    volume=*c->volume;
    c->request->volume=quiet?volume/4:volume;
    c->request->fileId=sample;
    c->request->owner=-1;
    c->request->loopCount=1;
    (void)DigitalSoundPlaySample(c->device,c->operations,c->request);
}

void WalkerCombatSound(const WalkerSoundContext *c,
    int32_t walkerId)
{
    switch(c->walkers[walkerId].type){
    case 11:case 43:case 55:WalkerSoundPlay(c,walkerId,11,2);break;
    case 12:case 44:case 54:WalkerSoundPlay(c,walkerId,12,2);break;
    case 13:case 45:case 56:case 99:WalkerSoundPlay(c,walkerId,13,2);break;
    case 78:case 93:case 100:WalkerSoundPlay(c,walkerId,17,2);break;
    default:break;
    }
}
