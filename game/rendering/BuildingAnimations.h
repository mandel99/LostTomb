#pragma once
#include "rendering/ImageDraw.h"
#include "walker/RecordQueries.h"

typedef struct BuildingAnimationContext {
 ImageDrawContext *draw;
 const SpriteGroupRecord *groups; /* 0x00F55BB0 */
 const WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} BuildingAnimationContext;

int32_t BuildingDrawSpriteAtOffset(const BuildingAnimationContext *c,int32_t image,int32_t x,int32_t y,int32_t dx,int32_t dy);
void BuildingDrawShipwrightAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y,uint32_t holder);
int32_t BuildingDrawFishingWharfAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y,int32_t boat);
int32_t BuildingDrawMineAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y);
int32_t BuildingDrawQuarryAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y);
int32_t BuildingDrawBandstandAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y);
int32_t BuildingDrawConservatoryAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y);
int32_t BuildingDrawBoothAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y);
int32_t BuildingDrawPavilionAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y);
int32_t BuildingDrawDanceSchoolAnimation(const BuildingAnimationContext *c,int32_t image,int32_t frame,int32_t x,int32_t y);
