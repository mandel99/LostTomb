#pragma once

#include <stdint.h>

#include "runtime/MusicPopulation.h"
#include "runtime/SoundEffectInitialization.h"
#include "runtime/SoundFileTable.h"
#include "runtime/DigitalSoundDevice.h"

enum {
    SoundInitializationFileCapacity = 500,
    SoundInitializationForceTrackSelection = 1
};

/* The two native result cells are not adjacent. */
typedef struct SoundInitializationState {
    int32_t *digitalOutputResult; /* 0x00F55B88 */
    int32_t *postConfigurationSentinel; /* 0x00F55B80 */
} SoundInitializationState;

typedef struct SoundInitializationOperations {
    void *userData;
    void (*loadMusicConfiguration)(void *userData,
                                     MusicManager *musicManager); /* 0x00539250 */
    void (*registerObjectSoundFiles)(void *userData); /* 0x00539D60 */
    void (*registerEnvironmentSoundFiles)(void *userData); /* 0x0053BCF0 */
    void (*registerFigureSoundFiles)(void *userData); /* 0x0053B130 */
} SoundInitializationOperations;

typedef struct SoundInitializationContext {
    SoundInitializationState *state;
    const DigitalSoundDeviceContext *digitalSound;
    SoundFileTable *soundFileTable; /* 0x00E92BF8 */
    const SoundFileMemoryOperations *fileMemory;
    MusicManager *musicManager; /* 0x00E39180 */
    int32_t musicCategory;
    int32_t cityPopulation;
    SoundEffectFileIds *interfaceSoundFileIds;
    const SoundFileIdLoadContext *interfaceSoundFileLoadContext;
    const SoundInitializationOperations *operations;
} SoundInitializationContext;

/* Native entry 0x005394F0. Inputs formerly read from process globals are
   explicit; four remaining subprocedures stay typed operations. */
void SoundInitialize(
    const SoundInitializationContext *context);
