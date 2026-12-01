#ifndef PHARAOH_BUILDING_LIFECYCLE_DATA_H
#define PHARAOH_BUILDING_LIFECYCLE_DATA_H

#include "pharaoh/building/lifecycle.h"

/* Static native tables consumed by PharaohLifecycleContext owners. */
extern const int32_t pharaoh_lifecycle_complex_parts[8][4];           /* 0x005DF78C */
extern const PharaohLifecyclePartRect pharaoh_lifecycle_part_rects[4]; /* 0x005DF814 */
extern const int32_t pharaoh_lifecycle_square_offsets[36][2];         /* 0x005CCD10 */
extern const int32_t pharaoh_lifecycle_neighbour_offsets[8];          /* 0x005F80FC */
extern const int32_t pharaoh_lifecycle_dust_center[6];                /* 0x005DC5FC */
extern const int32_t pharaoh_lifecycle_dust_pixel[6];                 /* 0x005DC614 */
extern const PharaohLifecycleDustOffset pharaoh_lifecycle_dust_offsets[16]; /* 0x005DC62C */
extern const PharaohLifecycleDustFlag pharaoh_lifecycle_dust_flags[16];     /* 0x005DC6AC */
extern const PharaohLifecycleMaskCell pharaoh_lifecycle_monument_mask[91];  /* 0x005DF9B0 */
extern const int32_t pharaoh_lifecycle_corner_offsets[4][2];          /* 0x005E00CC */

#endif
