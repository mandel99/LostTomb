#include "pharaoh/runtime/frame_pixel_effect_live.h"
#include "pharaoh/core/integer_clamp.h"
static uint32_t advance_seed(uint32_t seed)
{
    for(int i=0;i<31;++i)seed=(seed>>1)|(((seed^(seed>>4))&1u)<<30);
    return seed;
}
/* Two native inlined sequences have different store ordering. */
static uint32_t advance(const PharaohRandomGeneratorContext *r,uint32_t *s1,uint32_t *s2,int noise)
{
    PharaohRandomGeneratorValues *v=r->values;
    r->pool[*r->pool_index]=v->random_1_7_bit;
    ++*r->pool_index;
    if(*r->pool_index>=100)*r->pool_index=0;
    *s1=advance_seed(*s1);*s2=advance_seed(*s2);
    v->random_1_7_bit=*s1&127u;
    if(!noise)v->random_1_15_bit=*s1&32767u;
    v->random_1_3_bit=*s1&7u;
    if(!noise)v->seed_2=*s2;
    v->random_2_15_bit=*s2&32767u;
    if(noise)v->seed_2=*s2;
    if(!noise)v->seed_1=*s1;
    v->random_2_7_bit=*s2&127u;
    if(noise){v->seed_1=*s1;v->random_1_15_bit=*s1&32767u;}
    v->random_2_3_bit=*s2&7u;
    return *s1&32767u;
}
/* 0x004D0650 */
void pharaoh_frame_pixel_effect_live(PharaohFramePixelEffect *effect,
    const PharaohFramePixelEffectContext *c,int32_t surface_index)
{
    if(effect->steps<=0 || effect->pixel_format==PHARAOH_SCREEN_FADE_FORMAT_UNSUPPORTED)return;
    int32_t brightness=effect->level;
    --effect->steps;
    const PharaohRandomGeneratorContext *r=c->random;
    uint32_t s1=r->values->seed_1,s2=r->values->seed_2;
    if(effect->jitter){
        uint32_t random=advance(r,&s1,&s2,0);
        brightness=(int32_t)((uint32_t)brightness+(random&15u)-8u);
    }
    const int32_t height=effect->height,width=effect->width;
    uint16_t *pixel=effect->pixels[surface_index];
    const int32_t limit=*c->alternate_mode!=0?*c->alternate_width:*c->normal_width;
    if(effect->mode==PHARAOH_SCREEN_FADE_MODE_BRIGHTNESS){
        const int32_t format=effect->pixel_format;
        if(format!=PHARAOH_SCREEN_FADE_FORMAT_RGB555 && format!=PHARAOH_SCREEN_FADE_FORMAT_RGB565)return;
        for(int32_t y=0;y<height;++y){
            for(int32_t x=0;x<width;++x,++pixel){
                if(x>=limit || y<30)continue;
                const uint32_t color=*pixel;
                const int32_t level=(int32_t)(((color>>11)+(color&31u))>>1);
                const uint32_t v=(uint32_t)pharaoh_int32_clamp((int32_t)((uint32_t)level+(uint32_t)brightness),0,31);
                *pixel=(uint16_t)(((v<<5|v)<<(format==PHARAOH_SCREEN_FADE_FORMAT_RGB565?6:5))|v);
            }
        }
        return;
    }
    for(int32_t y=0;y<height;++y){
        const uint32_t random=advance(r,&s1,&s2,1);
        for(int32_t x=0;x<width;++x,++pixel){
            if(x>=limit || y<30)continue;
            if((((uint32_t)x+random)&127u)==0){
                *pixel=0xffffu;
                if(effect->pixel_format==PHARAOH_SCREEN_FADE_FORMAT_RGB555)*pixel=0x7fffu;
            }else{
                uint32_t value=*pixel;
                if(effect->pixel_format==PHARAOH_SCREEN_FADE_FORMAT_RGB555)*pixel=(uint16_t)(((value>>1)&0x3defu)|(value&0x8000u));
                else *pixel=(uint16_t)(((value>>1)&0x7800u)|((value>>1)&0x03e0u)|((value>>1)&0x000fu));
            }
            s1=r->values->seed_1;s2=r->values->seed_2;
        }
    }
}
