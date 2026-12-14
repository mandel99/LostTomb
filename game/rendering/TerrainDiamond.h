#pragma once
#include "rendering/Primitives.h"

typedef struct TerrainRasterTarget {
    uint8_t *surfacePixels;
    int32_t pitchBytes, x, y;
    uint16_t tint;
} TerrainRasterTarget;

/* Six native PUSHAD/POPAD leaves; their consumers discard EAX. Source is one
 * packed1800-byte diamond. Clip3 selects the lower half,4 the upper half. */
void TerrainDiamondDraw(const TerrainRasterTarget *target,const uint8_t *pixels,int32_t clip); /*00427A20 */
void TerrainDiamondMask(const TerrainRasterTarget *target,const uint8_t *pixels,int32_t clip); /*00428C00 */
void TerrainDiamondDrawLeft(const TerrainRasterTarget *target,const uint8_t *pixels,int32_t clip); /*0042A160 */
void TerrainDiamondMaskLeft(const TerrainRasterTarget *target,const uint8_t *pixels,int32_t clip); /*0042AA00 */
void TerrainDiamondDrawRight(const TerrainRasterTarget *target,const uint8_t *pixels,int32_t clip); /*0042B440 */
void TerrainDiamondMaskRight(const TerrainRasterTarget *target,const uint8_t *pixels,int32_t clip); /*0042BCF0 */

typedef struct TerrainFootprintContext {
    SpriteClipState *clip;
    const uint8_t *pixels; /* [0x00D3B5B8] plus image offset [0x00E36C80] */
    uint8_t *surfacePixels; /* value of 0x00E92E18 */
    int32_t pitchBytes;     /* 0x00E38D94 */
    uint16_t tint;           /* 0x0070E120 */
} TerrainFootprintContext;

int32_t TerrainFootprintDraw2(TerrainFootprintContext *); /*0042C740 */
int32_t TerrainFootprintDraw3(TerrainFootprintContext *); /*0042C9A0 */
int32_t TerrainFootprintDraw4(TerrainFootprintContext *); /*0042CEE0 */
int32_t TerrainFootprintDraw5(TerrainFootprintContext *); /*0042D810 */
int32_t TerrainFootprintDraw6(TerrainFootprintContext *); /*0042E680 */
