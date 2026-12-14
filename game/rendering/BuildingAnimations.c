#include "rendering/BuildingAnimations.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"

_Static_assert(offsetof(SpriteImageRecordContext,spriteOffsetX)==0x22 && offsetof(SpriteImageRecordContext,spriteOffsetY)==0x24,"native sprite placement words");
_Static_assert(offsetof(WalkerQueryRecord,state)==0x0e && offsetof(WalkerQueryRecord,actionState)==0x38 && offsetof(WalkerQueryRecord,type)==0x0a,"native walker fields relative to BCD5F8");

/* Group numbers are indices in the native image collection, not image IDs. */
enum WorldAnimationGroup {
    WorldGroupFishingWharf = 515,
    WorldGroupDanceSchoolAnimation = 583,
    WorldGroupBoothAnimation = 584,
    WorldGroupBandstandGateAnimation = 586,
    WorldGroupBandstandStageAnimation = 587,
    WorldGroupShipwrightAnimation = 622,
    WorldGroupFishingWharfBoatAnimation = 623,
    WorldGroupMineAnimation = 625,
    WorldGroupQuarryFirstAnimation = 626,
    WorldGroupQuarrySecondAnimation = 627,
    WorldGroupShipwrightTransportAnimation = 629,
    WorldGroupShipwrightFishingAnimation = 631,
    WorldGroupFishingWharfIdleAnimation = 632
};
enum WorldAnimationHolder {
    WorldHolderIdMask = 4095,
    WorldHolderKindMask = 61440,
    WorldHolderWalkerType = 4096,
    WorldHolderWalkerId = 8192
};
typedef struct { int32_t x,y; } WorldAnimationOffset;

static int32_t AnimationImage(const BuildingAnimationContext *c,int32_t group,int32_t frame)
{
    return (int32_t)((uint32_t)SpriteGroupFirstImage(c->groups,group)+(uint32_t)frame-1u);
}
int32_t BuildingDrawSpriteAtOffset(const BuildingAnimationContext *c,int32_t image,int32_t x,int32_t y,int32_t dx,int32_t dy)
{
    const SpriteImageRecordContext *header=SpriteImageRecord(c->draw->images,*c->draw->imageCount,image);
    int32_t drawX=(int32_t)((uint32_t)x+(uint32_t)dx-(uint32_t)(int32_t)header->spriteOffsetX);
    int32_t drawY=(int32_t)((uint32_t)y+(uint32_t)dy-(uint32_t)(int32_t)header->spriteOffsetY);
    return ImageDraw(c->draw,image,drawX,drawY);
}
void BuildingDrawShipwrightAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y,uint32_t holder)
{
    static const WorldAnimationOffset places[4]={{110,20},{85,20},{85,20},{100,10}};
    int32_t group=WorldGroupShipwrightAnimation;
    uint32_t kind=holder&WorldHolderKindMask,id=holder&WorldHolderIdMask;
    const WorldAnimationOffset *place;
    if(!holder)return;
    if(kind==WorldHolderWalkerType){
        if(id==25)group=WorldGroupShipwrightFishingAnimation;
        else if(id==77)group=WorldGroupShipwrightTransportAnimation;
    }else if(kind==WorldHolderWalkerId){
        const WalkerQueryRecord *walker=&c->walkers[id];
        if(walker->state!=WalkerStateAlive||walker->actionState==WalkerActionDying)return;
        if(walker->type==Transport)group=WorldGroupShipwrightTransportAnimation;
    }
    place=&places[(int32_t)((uint32_t)image-(uint32_t)SpriteGroupFirstImage(c->groups,523))];
    (void)BuildingDrawSpriteAtOffset(c,AnimationImage(c,group,frame),x,y,place->x,place->y);
}
int32_t BuildingDrawFishingWharfAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y,int32_t boat)
{
    static const WorldAnimationOffset places[8]={{75,10},{78,7},{62,18},{48,8},{75,10},{78,7},{62,18},{48,8}};
    uint32_t view=(uint32_t)image-(uint32_t)SpriteGroupFirstImage(c->groups,WorldGroupFishingWharf);
    uint32_t imageView=(view-1u)&3u;
    int32_t group=WorldGroupFishingWharfIdleAnimation,drawImage;
    if(boat&&c->walkers[boat].actionState==FishingBoatActionUnloading){
        group=WorldGroupFishingWharfBoatAnimation;
        view+=4u;
    }
    drawImage=(int32_t)((uint32_t)SpriteGroupFirstImage(c->groups,group)+(uint32_t)frame*4u-4u+imageView);
    return BuildingDrawSpriteAtOffset(c,drawImage,x,y,places[view].x,places[view].y);
}
int32_t BuildingDrawMineAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y)
{
    (void)image;
    return BuildingDrawSpriteAtOffset(c,AnimationImage(c,WorldGroupMineAnimation,frame),x,y,54,15);
}
int32_t BuildingDrawQuarryAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y)
{
    (void)image;
    (void)BuildingDrawSpriteAtOffset(c,AnimationImage(c,WorldGroupQuarryFirstAnimation,frame),x,y,90,17);
    return BuildingDrawSpriteAtOffset(c,AnimationImage(c,WorldGroupQuarrySecondAnimation,frame),x,y,40,20);
}
int32_t BuildingDrawBandstandAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y)
{
    if((uint32_t)image==SpriteGroupFirstImage(c->groups,361))
        return BuildingDrawSpriteAtOffset(c,AnimationImage(c,WorldGroupBandstandGateAnimation,frame),x,y,52,-3);
    return BuildingDrawSpriteAtOffset(c,AnimationImage(c,WorldGroupBandstandStageAnimation,frame),x,y,20,0);
}
int32_t BuildingDrawConservatoryAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y)
{
    (void)image;
    return BuildingDrawSpriteAtOffset(c,AnimationImage(c,WorldGroupBandstandStageAnimation,frame),x,y,82,14);
}
int32_t BuildingDrawBoothAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y)
{
    (void)image;
    return BuildingDrawSpriteAtOffset(c,AnimationImage(c,WorldGroupBoothAnimation,frame),x,y,29,14);
}
int32_t BuildingDrawPavilionAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y)
{
    (void)image;
    return BuildingDrawSpriteAtOffset(c,AnimationImage(c,WorldGroupDanceSchoolAnimation,frame),x,y,64,0);
}
int32_t BuildingDrawDanceSchoolAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y)
{
    (void)image;
    return BuildingDrawSpriteAtOffset(c,AnimationImage(c,WorldGroupDanceSchoolAnimation,frame),x,y,108,1);
}
