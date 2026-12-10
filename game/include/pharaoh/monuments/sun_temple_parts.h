#ifndef PHARAOH_MONUMENTS_SUN_TEMPLE_PARTS_H
#define PHARAOH_MONUMENTS_SUN_TEMPLE_PARTS_H
#include "pharaoh/monuments/image_updates.h"
#include "pharaoh/monuments/startup_geometry.h"

/* Pharaoh.exe 0x00601DD8: the sun temple part rows (offset, size, kind). The
   startup geometry 0x00541D50 fills their tile and view offsets; the
   construction (0x005417B0), image (0x00541920), size (0x00541AB0) and work
   (0x00541DE0) code read them. */
extern PharaohMonumentImagePart pharaoh_sun_temple_parts[PHARAOH_SUN_TEMPLE_PART_COUNT];

#endif
