#pragma once

#include "runtime/MusicManager.h"

_Static_assert(offsetof(MusicTrack, minimumPopulation) == 0x68,
    "native music-track minimum-population offset");
_Static_assert(offsetof(MusicTrack, maximumPopulation) == 0x6c,
    "native music-track maximum-population offset");
_Static_assert(offsetof(MusicManager, firstTrack) == 0x59a54,
    "native music-manager first-track offset");
_Static_assert(offsetof(MusicManager, currentTrack) == 0x59a60,
    "native music-manager current-track offset");
_Static_assert(offsetof(MusicManager, waiting) == 0x59a6c,
    "native music-manager waiting offset");

/* Original address 0x00539A50. */
void MusicManagerSetRange(MusicManager *manager,
    int32_t firstTrack, int32_t lastTrack);

/* Original address 0x00539730. population and category are the typed values
   read from the active city player and current music category by the EXE. */
void MusicManagerSelectPopulationRange(
    MusicManager *manager, int32_t category, int32_t population,
    int32_t force);
