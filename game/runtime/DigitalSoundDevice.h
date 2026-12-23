#pragma once

#include <stdint.h>

typedef struct DigitalSoundWaveFormat {
    uint16_t formatTag;
    uint16_t channelCount;
    uint32_t samplesPerSecond;
    uint32_t averageBytesPerSecond;
    uint16_t blockAlign;
    uint16_t bitsPerSample;
} DigitalSoundWaveFormat;

/* The OSVERSIONINFOA record 0x0055E6C4 passes to GetVersionExA. */
typedef struct DigitalSoundVersionInfo {
    uint32_t size;
    uint32_t majorVersion;
    uint32_t minorVersion;
    uint32_t buildNumber;
    uint32_t platformId;
    char servicePack[128];
} DigitalSoundVersionInfo;

typedef struct DigitalSoundSample {
    /* The native reset writes ten dwords; their individual meanings remain
       unresolved, so retain their observed positional identity. */
    uint32_t nativeWord00;
    uint32_t nativeWord04;
    uint32_t nativeWord08;
    uint32_t nativeWord0c;
    uint32_t nativeWord10;
    uint32_t nativeWord14;
    uint32_t nativeWord18;
    uint32_t nativeWord1c;
    uint32_t nativeWord20;
    uint32_t nativeWord24;
} DigitalSoundSample;

typedef struct DigitalSoundCacheEntry {
    int32_t fileId;
    uint32_t lockedData;
    int32_t activeReferences;
} DigitalSoundCacheEntry;

typedef struct DigitalSoundFileEntry {
    const char *name;
    uint32_t reserved;
} DigitalSoundFileEntry;

typedef struct DigitalSoundRequest {
    int32_t owner;
    int32_t fileId;
    int32_t volume;
    int32_t pan;
    int32_t loopCount;
} DigitalSoundRequest;

/* Fields used by the native 0x0055E6C4 sound object. Opaque byte ranges
   preserve the observed offsets without assigning names to unrelated state. */
typedef struct DigitalSoundDeviceState {
    uint32_t reserved;
    int32_t soundFileCount;
    DigitalSoundFileEntry *soundFiles;
    uint32_t soundDefaults[26][3];  /* copied from the constructor's table argument */
    /* Set to 1 and -1 by the constructor 0x0055E38B (0x0055E524/0x0055E531);
       no other instruction in 0x0055C000-0x00560000 addresses them. */
    uint32_t constructedFlag;
    uint32_t constructedMarker;
    int32_t streamMusicVolume;
    int32_t sampleVolume;
    int32_t streamSpeechVolume;
    int32_t streamCityVolume;
    uint8_t reserved15c[8];
    int32_t spatialProviderKind; /* +0x164; 5 until a provider opens */
    uint32_t reverbEnabled;
    uint32_t reverbLevel;
    uint32_t reverbReflectTime;
    uint32_t reverbDecayTime;
    uint32_t waveDevice;
    DigitalSoundWaveFormat waveFormat;
    int32_t sampleRate;
    int32_t bitsPerSampleSource;
    int32_t channels;
    int32_t sampleCount;
    uint32_t *sampleHandles;
    uint32_t *auxiliaryHandles;
    uint32_t reserved2;
    DigitalSoundSample *samples;
    DigitalSoundCacheEntry *cacheEntries;
    uint8_t opaque1b0To1d7[0x28];
    uint32_t streamHandles[3];
    int32_t spatialSampleCount;
    uint32_t spatialDevice;
    uint32_t eaxSupported;
    uint32_t *spatialSampleHandles;
    DigitalSoundSample *spatialSamples;
    DigitalSoundCacheEntry *spatialCacheEntries;
    uint32_t eaxEnvironment;
    uint32_t soundDisabled;
} DigitalSoundDeviceState;

typedef struct DigitalSoundDeviceOperations {
    void *userData;
    int32_t (*getWindowsVersion)(void *userData,
        DigitalSoundVersionInfo *info); /* GetVersionExA, IAT 0x0056F124 */
    void (*ailStartup)(void *userData); /* IAT 0x0056F2DC */
    int32_t (*ailSetPreference)(void *userData,
        uint32_t preferenceId, uint32_t value); /* IAT 0x0056F2E0 */
    int32_t (*waveOutOpen)(void *userData, uint32_t *waveDevice,
        uint32_t deviceId, uint32_t flags,
        const DigitalSoundWaveFormat *format); /* IAT 0x0056F2E4 */
    void (*outputDebugString)(void *userData, const char *message); /* OutputDebugStringA, IAT 0x0056F0F8 */
    void (*endSample)(void *userData, uint32_t sampleHandle); /* IAT 0x0056F2CC */
    void (*endSpatialSample)(void *userData, uint32_t sampleHandle); /* IAT 0x0056F2C8 */
    void *(*allocateBytes)(void *userData, uint32_t byteCount); /* operator new 0x00561A1D */
    void (*deallocateBytes)(void *userData, void *allocation); /* operator delete 0x00561A2B */
    uint32_t (*allocateSampleHandle)(void *userData,
        uint32_t waveDevice); /* IAT 0x0056F2F4 */
    void (*releaseSampleHandle)(void *userData, uint32_t sampleHandle); /* IAT 0x0056F2F0 */
    void (*freeLockedMemory)(void *userData, uint32_t lockedData); /* IAT 0x0056F308 */
    int32_t (*sampleStatus)(void *userData, uint32_t sampleHandle); /* IAT 0x0056F2C0 */
    uint32_t (*fileRead)(void *userData, const char *name, uint32_t flags); /* IAT 0x0056F2B4 */
    void (*initializeSample)(void *userData, uint32_t sampleHandle); /* IAT 0x0056F2B8 */
    void (*setSampleFile)(void *userData, uint32_t sampleHandle,
        uint32_t lockedData, uint32_t flags); /* IAT 0x0056F2BC */
    void (*setSampleLoopCount)(void *userData, uint32_t sampleHandle,
        uint32_t loopCount); /* IAT 0x0056F2A0 */
    void (*setSamplePan)(void *userData, uint32_t sampleHandle,
        uint32_t pan); /* IAT 0x0056F2A4 */
    void (*setSampleVolume)(void *userData, uint32_t sampleHandle,
        uint32_t volume); /* IAT 0x0056F2F8 */
    void (*setSampleReverb)(void *userData, uint32_t sampleHandle,
        uint32_t level, uint32_t reflectTime, uint32_t decayTime); /* IAT 0x0056F2FC */
    void (*startSample)(void *userData, uint32_t sampleHandle); /* IAT 0x0056F2B0 */
} DigitalSoundDeviceOperations;

/* AIL_sample_loop_count, IAT 0x0056F2C4. */
typedef int32_t (*DigitalSoundLoopCountFunction)(
    void *userData, uint32_t sampleHandle);

typedef struct DigitalSoundDeviceContext {
    DigitalSoundDeviceState *state;
    const DigitalSoundDeviceOperations *operations;
} DigitalSoundDeviceContext;

/* Native entry 0x0055E5D2: resets one ten-dword sample record. */
void DigitalSoundSampleReset(
    DigitalSoundDeviceState *state, int32_t sampleIndex);
void DigitalSoundSetSampleVolume(
    DigitalSoundDeviceState *state, int32_t volume);

/* Native entry 0x0055EC7C: stop sample and spatial-sample ranges unless the
   native sound-disabled field is set. */
void DigitalSoundStopAll(
    DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations);
int32_t DigitalSoundStopSample(
    DigitalSoundDeviceState *state, int32_t sampleIndex,
    const DigitalSoundDeviceOperations *operations); /* 0x0055EB99 */
int32_t DigitalSoundStopSpatialSample(
    DigitalSoundDeviceState *state, int32_t sampleIndex,
    const DigitalSoundDeviceOperations *operations); /* 0x0055EBD4 */
int32_t DigitalSoundStopLoopingSamples(
    DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations,
    DigitalSoundLoopCountFunction sampleLoopCount,
    void *loopCountUserData); /* 0x0055EC0F */

/* Native entry 0x0055DEA2: replace the device's four sample-pool arrays. */
int32_t DigitalSoundPoolResize(
    DigitalSoundDeviceState *state, int32_t requestedSampleCount,
    const DigitalSoundDeviceOperations *operations);

/* Native entry 0x0055E6C4: OS gate, Miles setup, wave format, wave output,
   five-sample pool, and cache initialization. */
int32_t DigitalSoundDeviceInitialize(
    const DigitalSoundDeviceContext *context);

/* Complete C translations of native sample-cache/playback entries. */
void DigitalSoundRefreshCacheReferences(
    DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations); /* 0x0055ECF3 */
int32_t DigitalSoundFindAvailableChannel(
    const DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations); /* 0x0055F02D */
int32_t DigitalSoundFindCachedSample(
    const DigitalSoundDeviceState *state,
    const DigitalSoundRequest *request); /* 0x0055F07F */
int32_t DigitalSoundFindChannelByFileId(
    const DigitalSoundDeviceState *state,
    int32_t fileId); /* 0x0055EFDC */
void DigitalSoundSpatialSampleReset(
    DigitalSoundDeviceState *state,
    int32_t sampleIndex); /* 0x0055FA1C */
int32_t DigitalSoundFindCachedSpatialSample(
    const DigitalSoundDeviceState *state,
    const DigitalSoundRequest *request); /* 0x0055FB6F */
int32_t DigitalSoundLoadSampleCache(
    DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations,
    const DigitalSoundRequest *request, int32_t channel); /* 0x0055EDD0 */
int32_t DigitalSoundPlaySample(
    DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations,
    const DigitalSoundRequest *request); /* 0x0055F0E8 */
