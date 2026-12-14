#pragma once
#include "rendering/CityTop.h"
typedef struct OverlayTopOperations {
 void *userData;
 uint8_t (*showsBuilding)(void *,int32_t building); /*431690 AL*/
 void (*drawColumn)(void *,uint32_t overlay,int32_t building,int32_t x,int32_t y);
 void (*drawWaterTop)(void *,int32_t x,int32_t y); /*432320*/
 void (*drawTombTop)(void *,int32_t x,int32_t y); /*432820*/
 void (*drawDesirabilityTop)(void *,int32_t x,int32_t y); /*4339C0*/
 void (*drawFertilityTop)(void *,int32_t x,int32_t y); /*435050*/
 void (*drawResource)(void *,int32_t x,int32_t y,int32_t resource,int32_t slot); /*434AA0*/
} OverlayTopOperations;
typedef struct OverlayTopContext {
 CityTopContext *top;
 const OverlayTopOperations *operations;
} OverlayTopContext;
void CityDrawOverlayTop(OverlayTopContext *);
void CityRenderBindOverlayTop(CityRenderOperations *,OverlayTopContext *);
