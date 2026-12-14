#include "runtime/FramePixelEffectLive.h"
#include "core/IntegerClamp.h"
static uint32_t AdvanceSeed(uint32_t seed)
{
    for(int i=0;i<31;++i)seed=(seed>>1)|(((seed^(seed>>4))&1u)<<30);
    return seed;
}
/* Two native inlined sequences have different store ordering. */
static uint32_t Advance(const RandomGeneratorContext *r,uint32_t *s1,uint32_t *s2,int noise)
{
    RandomGeneratorValues *v=r->values;
    r->pool[*r->poolIndex]=v->random1_7Bit;
    ++*r->poolIndex;
    if(*r->poolIndex>=100)*r->poolIndex=0;
    *s1=AdvanceSeed(*s1);*s2=AdvanceSeed(*s2);
    v->random1_7Bit=*s1&127u;
    if(!noise)v->random1_15Bit=*s1&32767u;
    v->random1_3Bit=*s1&7u;
    if(!noise)v->seed2=*s2;
    v->random2_15Bit=*s2&32767u;
    if(noise)v->seed2=*s2;
    if(!noise)v->seed1=*s1;
    v->random2_7Bit=*s2&127u;
    if(noise){v->seed1=*s1;v->random1_15Bit=*s1&32767u;}
    v->random2_3Bit=*s2&7u;
    return *s1&32767u;
}
/* 0x004D0650 */
void FramePixelEffectLive(FramePixelEffect *effect,
    const FramePixelEffectContext *c,int32_t surfaceIndex)
{
    if(effect->steps<=0 || effect->pixelFormat==ScreenFadeFormatUnsupported)return;
    int32_t brightness=effect->level;
    --effect->steps;
    const RandomGeneratorContext *r=c->random;
    uint32_t s1=r->values->seed1,s2=r->values->seed2;
    if(effect->jitter){
        uint32_t random=Advance(r,&s1,&s2,0);
        brightness=(int32_t)((uint32_t)brightness+(random&15u)-8u);
    }
    const int32_t height=effect->height,width=effect->width;
    uint16_t *pixel=effect->pixels[surfaceIndex];
    const int32_t limit=*c->alternateMode!=0?*c->alternateWidth:*c->normalWidth;
    if(effect->mode==ScreenFadeModeBrightness){
        const int32_t format=effect->pixelFormat;
        if(format!=ScreenFadeFormatRgb555 && format!=ScreenFadeFormatRgb565)return;
        for(int32_t y=0;y<height;++y){
            for(int32_t x=0;x<width;++x,++pixel){
                if(x>=limit || y<30)continue;
                const uint32_t color=*pixel;
                const int32_t level=(int32_t)(((color>>11)+(color&31u))>>1);
                const uint32_t v=(uint32_t)Int32Clamp((int32_t)((uint32_t)level+(uint32_t)brightness),0,31);
                *pixel=(uint16_t)(((v<<5|v)<<(format==ScreenFadeFormatRgb565?6:5))|v);
            }
        }
        return;
    }
    for(int32_t y=0;y<height;++y){
        const uint32_t random=Advance(r,&s1,&s2,1);
        for(int32_t x=0;x<width;++x,++pixel){
            if(x>=limit || y<30)continue;
            if((((uint32_t)x+random)&127u)==0){
                *pixel=0xffffu;
                if(effect->pixelFormat==ScreenFadeFormatRgb555)*pixel=0x7fffu;
            }else{
                uint32_t value=*pixel;
                if(effect->pixelFormat==ScreenFadeFormatRgb555)*pixel=(uint16_t)(((value>>1)&0x3defu)|(value&0x8000u));
                else *pixel=(uint16_t)(((value>>1)&0x7800u)|((value>>1)&0x03e0u)|((value>>1)&0x000fu));
            }
            s1=r->values->seed1;s2=r->values->seed2;
        }
    }
}
