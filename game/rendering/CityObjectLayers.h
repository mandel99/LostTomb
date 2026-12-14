#pragma once
#include "rendering/CityGround.h"

typedef struct CityObjectLayerOperations {
 void *userData;
 void (*drawWalker)(void *,int32_t actor,int32_t x,int32_t y,uint32_t selection); /* 0x00438E50 */
 void (*drawGridValue)(void *,int32_t x,int32_t y); /* 0x0043E420 */
} CityObjectLayerOperations;
typedef struct CityObjectLayerContext {
 CityGroundContext *ground;
 const uint8_t *cycleEnabled; /* 0x00605B3D */
 uint32_t *cycleCounter; /* 0x0078D5EC */
 const uint32_t *debugGridA; /* 0x0078D7D8 */
 const uint32_t *debugGridB; /* 0x0078D7DC */
 const uint32_t *debugGridC; /* 0x0078D7D4 */
 const CityObjectLayerOperations *operations;
} CityObjectLayerContext;
void CityDrawHighWalkers(CityObjectLayerContext *context,uint32_t selection);
void CityDrawGridValues(CityObjectLayerContext *context);
void CityRenderBindObjectLayers(CityRenderOperations *operations,
 CityObjectLayerContext *context);
