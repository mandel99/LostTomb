#pragma once
#include <stdint.h>
#include "monuments/ImageUpdates.h"
#include "monuments/StartupGeometry.h"

enum {
    AbuSimbelStageBytes = 224,
    CaesareumStageNameCount = 20,
    LighthouseStageNameCount = 10
};

/* Pharaoh.exe 0x0056F348: the 56 four-byte Abu Simbel stage steps that
   0x00401BE0 walks. */
extern const uint8_t abuSimbelStageTable[AbuSimbelStageBytes];
/* The caesareum object's stage library names (+0x220, strings 0x005793DC
   downwards by 12) and the lighthouse object's (+0xB4, 0x005E4934 downwards). */
extern const char *const caesareumStageNames[CaesareumStageNameCount];
extern const char *const lighthouseStageNames[LighthouseStageNameCount];
/* The lighthouse object's two part records (+0x4C) as its constructor
   0x004E6400 seeds them through 0x004E5120: offset, size and kind. */
extern MonumentImagePart lighthouseParts[LighthousePartCount];

enum { SphinxStageLibraryRows = 17 };

/* Pharaoh.exe 0x00601660..0x0060172C: the three sphinx sprite libraries
   (slots 5..7) of each sphinx stage, which 0x0053D850 loads with the fixed
   fourth library 0x005791B8 "SPHINX1D" (slot 8). */
extern const char *const sphinxStageLibraryNames[SphinxStageLibraryRows][3];
extern const char sphinxFixedLibraryName[];
