#ifndef PHARAOH_MONUMENTS_COMPLEX_MONUMENT_TABLES_H
#define PHARAOH_MONUMENTS_COMPLEX_MONUMENT_TABLES_H
#include <stdint.h>
#include "pharaoh/monuments/image_updates.h"
#include "pharaoh/monuments/startup_geometry.h"

enum {
    PHARAOH_ABU_SIMBEL_STAGE_BYTES = 224,
    PHARAOH_CAESAREUM_STAGE_NAME_COUNT = 20,
    PHARAOH_LIGHTHOUSE_STAGE_NAME_COUNT = 10
};

/* Pharaoh.exe 0x0056F348: the 56 four-byte Abu Simbel stage steps that
   0x00401BE0 walks. */
extern const uint8_t pharaoh_abu_simbel_stage_table[PHARAOH_ABU_SIMBEL_STAGE_BYTES];
/* The caesareum object's stage library names (+0x220, strings 0x005793DC
   downwards by 12) and the lighthouse object's (+0xB4, 0x005E4934 downwards). */
extern const char *const pharaoh_caesareum_stage_names[PHARAOH_CAESAREUM_STAGE_NAME_COUNT];
extern const char *const pharaoh_lighthouse_stage_names[PHARAOH_LIGHTHOUSE_STAGE_NAME_COUNT];
/* The lighthouse object's two part records (+0x4C) as its constructor
   0x004E6400 seeds them through 0x004E5120: offset, size and kind. */
extern PharaohMonumentImagePart pharaoh_lighthouse_parts[PHARAOH_LIGHTHOUSE_PART_COUNT];

#endif
