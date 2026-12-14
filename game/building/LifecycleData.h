#pragma once

#include "building/Lifecycle.h"

/* Static native tables consumed by LifecycleContext owners. */
extern const int32_t lifecycleComplexParts[8][4];           /* 0x005DF78C */
extern const LifecyclePartRect lifecyclePartRects[4]; /* 0x005DF814 */
extern const int32_t lifecycleSquareOffsets[36][2];         /* 0x005CCD10 */
extern const int32_t lifecycleNeighbourOffsets[8];          /* 0x005F80FC */
extern const int32_t lifecycleDustCenter[6];                /* 0x005DC5FC */
extern const int32_t lifecycleDustPixel[6];                 /* 0x005DC614 */
extern const LifecycleDustOffset lifecycleDustOffsets[16]; /* 0x005DC62C */
extern const LifecycleDustFlag lifecycleDustFlags[16];     /* 0x005DC6AC */
extern const LifecycleMaskCell lifecycleMonumentMask[91];  /* 0x005DF9B0 */
extern const int32_t lifecycleCornerOffsets[4][2];          /* 0x005E00CC */
