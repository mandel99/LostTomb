#pragma once
#include "monuments/ImageUpdates.h"
#include "monuments/StartupGeometry.h"

/* Pharaoh.exe 0x00601DD8: the sun temple part rows (offset, size, kind). The
   startup geometry 0x00541D50 fills their tile and view offsets; the
   construction (0x005417B0), image (0x00541920), size (0x00541AB0) and work
   (0x00541DE0) code read them. */
extern MonumentImagePart sunTempleParts[SunTemplePartCount];

/* Pharaoh.exe 0x00603228: the sun temple stage libraries the image query
   0x005414B0 loads by the temple's construction stage. */
extern const char *const sunTempleStageScripts[3];
