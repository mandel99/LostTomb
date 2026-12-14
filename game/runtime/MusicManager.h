#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/CrtRandom.h"

typedef struct MusicTrack {
    char path[100];
    int32_t delay;
    int32_t minimumPopulation;
    int32_t maximumPopulation;
} MusicTrack;

typedef struct MusicCategory {
    MusicTrack tracks[60];
    int32_t ambientAfter[50];
    int32_t trackCount;
    int32_t ambientCount;
} MusicCategory;

typedef struct MusicManager {
    MusicCategory categories[53];
    int32_t enabled;
    int32_t firstTrack;
    int32_t lastTrack;
    int32_t previousTrack;
    int32_t currentTrack;
    int32_t phase;
    uint32_t tick;
    int32_t waiting;
    /* The frame 004D6B60 keeps its battle-music flag in this last member
       (native cell E92BF0); the constructor clears it with the others. */
    int32_t battleActive;
} MusicManager;

_Static_assert(sizeof(MusicTrack) == 0x70,
               "music track native stride");
_Static_assert(offsetof(MusicCategory, trackCount) == 0x1b08,
               "music category track-count offset");
_Static_assert(sizeof(MusicCategory) == 0x1b10,
               "music category native stride");
_Static_assert(offsetof(MusicManager, enabled) == 0x59a50,
               "music enabled native offset");
_Static_assert(sizeof(MusicManager) == 0x59a74,
               "music manager native size");

/* Native entry 0x00539A40 writes the enabled field and returns void. */
void MusicManagerSetEnabled(MusicManager *manager,
                                      int32_t enabled);

/* Complete C translations of Pharaoh.exe 0x00539550 and 0x005395E0. */
MusicManager *MusicManagerConstruct(
    MusicManager *manager);
void MusicGlobalConstruct(MusicManager *manager);
int32_t MusicManagerAddTrack(MusicManager *manager,
    const char *path, int32_t category, int32_t delay,
    int32_t minimumPopulation, int32_t maximumPopulation, int32_t ambient);

typedef struct MusicUpdateState {
    MusicManager *manager; /* 0x00E39180 */
    CrtRandom *random; /* 0x00604950 */
    int32_t soundReady;
    uint8_t windowActive;
    int8_t categoryIndex;
    int32_t population;
    int32_t volume;
    uint32_t *delayMs; /* 0x00F55B98 */
    void *userData;
    void (*setVolume)(void *userData, int32_t volume); /* 0x0055F38D */
    void (*playStream)(void *userData, const char *path,
        int32_t parameter1, int32_t parameter2); /* 0x0055F449 */
    uint32_t (*milliseconds)(void *userData); /* timeGetTime 0x0056F12C */
} MusicUpdateState;

/* Complete C translation of Pharaoh.exe 0x00539820. */
void MusicManagerUpdate(MusicUpdateState *state);
