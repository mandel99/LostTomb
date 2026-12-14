#pragma once
#include "rendering/CityGround.h"
#include "rendering/BuildingAnimations.h"

typedef struct CityTopOperations {
 void *userData;
 void (*drawPyramid)(void *,int32_t a0,int32_t a1,int32_t a2,int32_t a3); /*004EF550*/
 void (*drawAbuSimbel)(void *,int32_t a0,int32_t a1,int32_t a2); /*00401F70*/
 void (*draw00420a30)(void *,int32_t a0,int32_t a1); /*00420A30*/
 uint8_t (*isFarm)(void *,int32_t a0); /*00488030*/
 void (*drawFarm)(void *,int32_t a0,int32_t a1,int32_t a2,int32_t a3); /*00488C20*/
 void (*draw0041fff0)(void *,int32_t a0,int32_t a1); /*0041FFF0*/
 void (*draw004e5e90)(void *,int32_t a0,int32_t a1,int32_t a2); /*004E5E90*/
 void (*draw00542e10)(void *,int32_t a0,int32_t a1,int32_t a2); /*00542E10*/
 void (*draw00420050)(void *,int32_t a0,int32_t a1); /*00420050*/
 void (*draw004206f0)(void *,int32_t a0,int32_t a1); /*004206F0*/
 void (*draw00420d60)(void *,int32_t a0,int32_t a1); /*00420D60*/
 void (*draw00421920)(void *,int32_t a0,int32_t a1,int32_t a2); /*00421920*/
 void (*draw00421060)(void *,int32_t a0,int32_t a1); /*00421060*/
 void (*drawWalker)(void *,int32_t a0,int32_t a1,int32_t a2,uint32_t selection); /*00438E50*/
 void (*drawGranaryStores)(void *,int32_t a0,int32_t a1,int32_t a2,int32_t a3); /*00442280*/
 int32_t (*animationOffset)(void *,int32_t a0,int32_t a1); /*0040F2C0*/
 uint8_t (*isFloodplainFarm)(void *,int32_t a0); /*00488050*/
 void (*draw004c0160)(void *,int32_t a0,int32_t a1,int32_t a2); /*004C0160*/
 void (*drawBuildingDetails)(void *,int32_t a0,int32_t a1,int32_t a2); /*00436310*/
} CityTopOperations;
typedef struct CityTopContext {
 CityGroundContext *ground;
 ImageDrawContext *draw;
 const BuildingAnimationContext *animations;
 const uint8_t *sprites; /* 0x00ADC36C, per tile */
 const uint32_t *orientation; /* 0x00BCA2E0 */
 uint16_t *passSequence; /* 0x00775688 */
 const CityTopOperations *operations;
} CityTopContext;
void CityDrawTop(CityTopContext *,uint32_t actorParameter);
void CityRenderBindTop(CityRenderOperations *,CityTopContext *);
void CityTopDrawTypeAnimation(CityTopContext *,int32_t image,uint32_t frame,int32_t building,uint32_t footprint,int32_t x,int32_t y);
