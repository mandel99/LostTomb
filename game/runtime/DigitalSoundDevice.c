#include "runtime/DigitalSoundDevice.h"

#include <stddef.h>

enum {
    DigitalSoundNtPlatformId = 2,
    DigitalSoundMinimumNtMajor = 5,
    DigitalSoundPcmFormatTag = 1,
    DigitalSoundBitsPerByte = 8,
    DigitalSoundInitialSampleCount = 5,
    DigitalSoundPreference0x28 = 0x28,
    DigitalSoundPreference0x0f = 0x0f,
    DigitalSoundPreference0x28Value = 0x40000,
    DigitalSoundPreference0x0fValue = 0,
    DigitalSoundWaveDeviceId = 0,
    DigitalSoundSampleHandleStride = 4,
    DigitalSoundSampleWordCount = 10,
    DigitalSoundSampleWordStride = 4,
    DigitalSoundSampleCacheStride = 12
};

#define DigitalSoundWaveOpenFlags UINT32_MAX

static const char waveOutputFailureMessage[] =
    "Unable to initialize digital sound driver....\n";

_Static_assert(sizeof(void *) == 4,
    "Pharaoh sound-object pointers are 32-bit");
_Static_assert(sizeof(DigitalSoundWaveFormat) == 16,
    "Native wave format is 16 bytes");
_Static_assert(sizeof(DigitalSoundSample) == 0x28,
    "Native sound sample stride is 0x28 bytes");
_Static_assert(sizeof(DigitalSoundCacheEntry) == 0x0c,
    "Native sound cache stride is 0x0c bytes");
_Static_assert(offsetof(DigitalSoundDeviceState, sampleVolume) == 0x150,
    "Native sample volume offset");
_Static_assert(offsetof(DigitalSoundDeviceState, waveDevice) == 0x178,
    "Native wave device offset");
_Static_assert(offsetof(DigitalSoundDeviceState, waveFormat) == 0x17c,
    "Native wave format offset");
_Static_assert(offsetof(DigitalSoundDeviceState, sampleRate) == 0x18c,
    "Native sample rate offset");
_Static_assert(offsetof(DigitalSoundDeviceState, sampleCount) == 0x198,
    "Native sample count offset");
_Static_assert(offsetof(DigitalSoundDeviceState, sampleHandles) == 0x19c,
    "Native sample handle array offset");
_Static_assert(offsetof(DigitalSoundDeviceState, samples) == 0x1a8,
    "Native sample array offset");
_Static_assert(offsetof(DigitalSoundDeviceState, cacheEntries) == 0x1ac,
    "Native sound cache array offset");
_Static_assert(offsetof(DigitalSoundDeviceState,
    spatialSampleCount) == 0x1e4,
    "Native spatial sample count offset");
_Static_assert(offsetof(DigitalSoundDeviceState,
    spatialSampleHandles) == 0x1f0,
    "Native spatial sample handle array offset");
_Static_assert(offsetof(DigitalSoundDeviceState,
    spatialSamples) == 0x1f4,
    "Native spatial sample array offset");
_Static_assert(offsetof(DigitalSoundDeviceState,
    spatialCacheEntries) == 0x1f8,
    "Native spatial sound cache array offset");
_Static_assert(offsetof(DigitalSoundDeviceState,
    eaxEnvironment) == 0x1fc,
    "Native EAX environment offset");
_Static_assert(offsetof(DigitalSoundDeviceState, soundDisabled) == 0x200,
    "Native sound-disabled offset");
_Static_assert(sizeof(DigitalSoundDeviceState) == 0x204,
    "Native sound object span used by these procedures");
_Static_assert(offsetof(DigitalSoundDeviceState, soundFileCount) == 4 &&
    offsetof(DigitalSoundDeviceState, soundFiles) == 8,
    "Native sound file table offsets");
_Static_assert(offsetof(DigitalSoundDeviceState, reverbEnabled) == 0x168 &&
    offsetof(DigitalSoundDeviceState, reverbDecayTime) == 0x174,
    "Native sound reverb offsets");

void DigitalSoundSampleReset(
    DigitalSoundDeviceState *state, int32_t sampleIndex)
{
    DigitalSoundSample *const sample = &state->samples[sampleIndex];

    sample->nativeWord00 = UINT32_MAX;
    sample->nativeWord04 = UINT32_MAX;
    sample->nativeWord08 = UINT32_C(100);
    sample->nativeWord0c = UINT32_C(0x40);
    sample->nativeWord10 = UINT32_C(1);
    sample->nativeWord14 = UINT32_C(0);
    sample->nativeWord18 = UINT32_MAX;
    sample->nativeWord1c = UINT32_C(0);
    sample->nativeWord20 = UINT32_C(0);
    sample->nativeWord24 = UINT32_C(0);
}

/* Complete C translation of Pharaoh.exe 0x0055F67E. */
void DigitalSoundSetSampleVolume(
    DigitalSoundDeviceState *state, int32_t volume)
{
    state->sampleVolume = volume;
}

/* Complete C translation of Pharaoh.exe 0x0055EB99. */
int32_t DigitalSoundStopSample(
    DigitalSoundDeviceState *state, int32_t sampleIndex,
    const DigitalSoundDeviceOperations *operations)
{
    if (state->soundDisabled == 0) {
        operations->endSample(operations->userData,
            state->sampleHandles[sampleIndex]);
    }
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x0055EBD4. */
int32_t DigitalSoundStopSpatialSample(
    DigitalSoundDeviceState *state, int32_t sampleIndex,
    const DigitalSoundDeviceOperations *operations)
{
    if (state->soundDisabled == 0) {
        operations->endSpatialSample(operations->userData,
            state->spatialSampleHandles[sampleIndex]);
    }
    return 1;
}

/* Complete one-callee plus Miles-boundary C translation of 0x0055EC0F. */
int32_t DigitalSoundStopLoopingSamples(
    DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations,
    DigitalSoundLoopCountFunction sampleLoopCount,
    void *loopCountUserData)
{
    int32_t index;
    if (state->soundDisabled != 0)
        return 1;
    for (index = 0; index < state->sampleCount; ++index) {
        if (sampleLoopCount(loopCountUserData,
            state->sampleHandles[index]) == 0) {
            (void)DigitalSoundStopSample(state, index, operations);
        }
    }
    return 1;
}

void DigitalSoundStopAll(
    DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations)
{
    if (state->soundDisabled != 0) {
        return;
    }

    for (int32_t index = 0; index < state->sampleCount; ++index) {
        (void)DigitalSoundStopSample(state, index, operations);
    }
    for (int32_t index = 0; index < state->spatialSampleCount; ++index) {
        (void)DigitalSoundStopSpatialSample(
            state, index, operations);
    }
}

int32_t DigitalSoundPoolResize(
    DigitalSoundDeviceState *state, int32_t requestedSampleCount,
    const DigitalSoundDeviceOperations *operations)
{
    if (requestedSampleCount < 1) {
        return 0;
    }

    if (state->sampleHandles != NULL) {
        DigitalSoundStopAll(state, operations);
        for (int32_t index = 0; index < state->sampleCount; ++index) {
            DigitalSoundSampleReset(state, index);
            operations->releaseSampleHandle(operations->userData,
                state->sampleHandles[index]);
            if (state->cacheEntries[index].lockedData != 0) {
                operations->freeLockedMemory(operations->userData,
                    state->cacheEntries[index].lockedData);
                state->cacheEntries[index].lockedData = 0;
            }
        }
    }

    if (state->sampleHandles != NULL) {
        operations->deallocateBytes(operations->userData,
            state->sampleHandles);
        state->sampleHandles = NULL;
    }
    if (state->auxiliaryHandles != NULL) {
        operations->deallocateBytes(operations->userData,
            state->auxiliaryHandles);
        state->auxiliaryHandles = NULL;
    }
    if (state->samples != NULL) {
        operations->deallocateBytes(operations->userData, state->samples);
        state->samples = NULL;
    }
    if (state->cacheEntries != NULL) {
        operations->deallocateBytes(operations->userData,
            state->cacheEntries);
        state->cacheEntries = NULL;
    }

    const uint32_t count = (uint32_t)requestedSampleCount;
    const uint32_t handleArrayBytes = count *
        DigitalSoundSampleHandleStride;
    const uint32_t sampleArrayBytes = count *
        (DigitalSoundSampleWordCount * DigitalSoundSampleWordStride);
    const uint32_t cacheArrayBytes = count * DigitalSoundSampleCacheStride;

    state->sampleHandles = operations->allocateBytes(
        operations->userData, handleArrayBytes);
    if (state->sampleHandles == NULL) {
        return 0;
    }
    state->auxiliaryHandles = operations->allocateBytes(
        operations->userData, handleArrayBytes);
    if (state->auxiliaryHandles == NULL) {
        return 0;
    }
    state->samples = operations->allocateBytes(
        operations->userData, sampleArrayBytes);
    if (state->samples == NULL) {
        return 0;
    }
    state->cacheEntries = operations->allocateBytes(
        operations->userData, cacheArrayBytes);
    if (state->cacheEntries == NULL) {
        return 0;
    }

    state->sampleCount = requestedSampleCount;
    for (int32_t index = 0; index < state->sampleCount; ++index) {
        const uint32_t handle = operations->allocateSampleHandle(
            operations->userData, state->waveDevice);
        state->sampleHandles[index] = handle;
        if (handle == 0) {
            break;
        }
    }
    return 1;
}

int32_t DigitalSoundDeviceInitialize(
    const DigitalSoundDeviceContext *context)
{
    DigitalSoundDeviceState *const state = context->state;
    const DigitalSoundDeviceOperations *const operations =
        context->operations;
    DigitalSoundVersionInfo version;

    version.size = sizeof(version);
    if (operations->getWindowsVersion(operations->userData,
            &version) == 0) {
        return 0;
    }
    if (version.platformId == DigitalSoundNtPlatformId &&
        version.majorVersion < DigitalSoundMinimumNtMajor) {
        state->soundDisabled = 1;
        return 0;
    }

    operations->ailStartup(operations->userData);
    (void)operations->ailSetPreference(operations->userData,
        DigitalSoundPreference0x28,
        DigitalSoundPreference0x28Value);
    (void)operations->ailSetPreference(operations->userData,
        DigitalSoundPreference0x0f,
        DigitalSoundPreference0x0fValue);

    state->waveFormat.formatTag = DigitalSoundPcmFormatTag;
    state->waveFormat.channelCount = (uint16_t)state->channels;
    state->waveFormat.samplesPerSecond = (uint32_t)state->sampleRate;
    const uint32_t sampleBytes =
        (uint32_t)(state->bitsPerSampleSource /
            DigitalSoundBitsPerByte);
    uint32_t bytesPerSecond = (uint32_t)state->sampleRate * sampleBytes;
    bytesPerSecond *= (uint32_t)state->channels;
    state->waveFormat.averageBytesPerSecond = bytesPerSecond;
    state->waveFormat.blockAlign = (uint16_t)(
        sampleBytes * (uint32_t)state->channels);
    state->waveFormat.bitsPerSample =
        (uint16_t)state->bitsPerSampleSource;

    if (operations->waveOutOpen(operations->userData,
            &state->waveDevice, DigitalSoundWaveDeviceId,
            DigitalSoundWaveOpenFlags, &state->waveFormat) != 0) {
        operations->outputDebugString(operations->userData,
            waveOutputFailureMessage);
        return 0;
    }

    if (DigitalSoundPoolResize(state,
            DigitalSoundInitialSampleCount, operations) == 0) {
        return 0;
    }

    for (int32_t index = 0; index < state->sampleCount; ++index) {
        DigitalSoundSampleReset(state, index);
    }
    for (int32_t index = 0; index < state->sampleCount; ++index) {
        state->cacheEntries[index].fileId = -1;
        state->cacheEntries[index].lockedData = 0;
        state->cacheEntries[index].activeReferences = 0;
    }
    return 1;
}

void DigitalSoundRefreshCacheReferences(
    DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations)
{
    int32_t index;
    if (state->soundDisabled != 0)
        return;
    for (index = 0; index < state->sampleCount; ++index)
        state->cacheEntries[index].activeReferences = 0;
    for (index = 0; index < state->sampleCount; ++index) {
        if (operations->sampleStatus(operations->userData,
                state->sampleHandles[index]) == 4) {
            const int32_t cacheIndex =
                (int32_t)state->samples[index].nativeWord18;
            ++state->cacheEntries[cacheIndex].activeReferences;
        }
    }
}

int32_t DigitalSoundFindAvailableChannel(
    const DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations)
{
    int32_t index;
    for (index = 0; index < state->sampleCount; ++index) {
        if (operations->sampleStatus(operations->userData,
                state->sampleHandles[index]) != 4)
            return index;
    }
    return -1;
}

int32_t DigitalSoundFindCachedSample(
    const DigitalSoundDeviceState *state,
    const DigitalSoundRequest *request)
{
    int32_t index;
    for (index = 0; index < state->sampleCount; ++index) {
        if (state->cacheEntries[index].fileId == request->fileId &&
            state->cacheEntries[index].lockedData != 0)
            return index;
    }
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x0055EFDC. */
int32_t DigitalSoundFindChannelByFileId(
    const DigitalSoundDeviceState *state, int32_t fileId)
{
    for (int32_t index = 0; index < state->sampleCount; ++index) {
        if ((int32_t)state->samples[index].nativeWord04 == fileId)
            return index;
    }
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x0055FA1C. Word 0x18 is
   deliberately retained, matching the native nine-write reset. */
void DigitalSoundSpatialSampleReset(
    DigitalSoundDeviceState *state, int32_t sampleIndex)
{
    DigitalSoundSample *const sample =
        &state->spatialSamples[sampleIndex];

    sample->nativeWord00 = UINT32_MAX;
    sample->nativeWord04 = UINT32_MAX;
    sample->nativeWord08 = UINT32_C(100);
    sample->nativeWord0c = UINT32_C(0x40);
    sample->nativeWord10 = UINT32_C(1);
    sample->nativeWord14 = UINT32_C(0);
    sample->nativeWord1c = UINT32_C(0);
    sample->nativeWord20 = UINT32_C(0);
    sample->nativeWord24 = UINT32_C(0);
}

/* Complete C translation of Pharaoh.exe 0x0055FB6F. */
int32_t DigitalSoundFindCachedSpatialSample(
    const DigitalSoundDeviceState *state,
    const DigitalSoundRequest *request)
{
    for (int32_t index = 0; index < state->spatialSampleCount; ++index) {
        if (state->spatialCacheEntries[index].fileId == request->fileId &&
            state->spatialCacheEntries[index].lockedData != 0)
            return index;
    }
    return -1;
}

int32_t DigitalSoundLoadSampleCache(
    DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations,
    const DigitalSoundRequest *request, int32_t channel)
{
    int32_t slot = -1;
    int32_t index;
    DigitalSoundSample *sample;
    uint32_t data;

    if (state->soundDisabled != 0)
        return 1;
    if (state->soundFiles[request->fileId].name == NULL ||
        state->soundFiles[request->fileId].name[0] == '\0')
        return -1;

    for (index = 0; index < state->sampleCount; ++index) {
        if (state->cacheEntries[index].activeReferences == 0) {
            slot = index;
            break;
        }
    }
    if (slot == -1)
        return -1;

    if (state->cacheEntries[slot].lockedData != 0) {
        operations->freeLockedMemory(operations->userData,
            state->cacheEntries[slot].lockedData);
        DigitalSoundSampleReset(state, channel);
    }

    sample = &state->samples[channel];
    sample->nativeWord00 = (uint32_t)request->owner;
    sample->nativeWord04 = (uint32_t)request->fileId;
    sample->nativeWord08 = (uint32_t)request->volume;
    sample->nativeWord0c = (uint32_t)request->pan;
    sample->nativeWord10 = (uint32_t)request->loopCount;

    data = operations->fileRead(operations->userData,
        state->soundFiles[request->fileId].name, 0);
    state->cacheEntries[slot].lockedData = data;
    if (data == 0)
        return -1;

    state->cacheEntries[slot].fileId = request->fileId;
    operations->initializeSample(operations->userData,
        state->sampleHandles[channel]);
    operations->setSampleFile(operations->userData,
        state->sampleHandles[channel], data, 0);
    return slot;
}

int32_t DigitalSoundPlaySample(
    DigitalSoundDeviceState *state,
    const DigitalSoundDeviceOperations *operations,
    const DigitalSoundRequest *request)
{
    int32_t index;
    int32_t channel;
    int32_t cacheIndex;
    uint32_t handle;

    if (state->soundDisabled != 0 || request->fileId < 0 ||
        request->fileId > state->soundFileCount - 1)
        return -1;

    for (index = 0; index < state->sampleCount; ++index) {
        if (operations->sampleStatus(operations->userData,
                state->sampleHandles[index]) == 4 &&
            state->samples[index].nativeWord00 == (uint32_t)request->owner &&
            state->samples[index].nativeWord04 == (uint32_t)request->fileId)
            return -1;
    }

    channel = (int32_t)(int8_t)(uint8_t)
        DigitalSoundFindAvailableChannel(state, operations);
    if (channel == -1)
        return -1;

    DigitalSoundRefreshCacheReferences(state, operations);
    cacheIndex = (int32_t)(int8_t)(uint8_t)
        DigitalSoundFindCachedSample(state, request);
    if (cacheIndex == -1) {
        const int32_t result = DigitalSoundLoadSampleCache(
            state, operations, request, channel);
        if (result == -1)
            return -1;
        cacheIndex = (int32_t)(int8_t)(uint8_t)result;
    } else {
        operations->setSampleFile(operations->userData,
            state->sampleHandles[channel],
            state->cacheEntries[cacheIndex].lockedData, 0);
    }

    handle = state->sampleHandles[channel];
    operations->setSampleLoopCount(operations->userData, handle,
        (uint32_t)request->loopCount);
    operations->setSamplePan(operations->userData, handle,
        (uint32_t)request->pan);
    operations->setSampleVolume(operations->userData, handle,
        (uint32_t)request->volume);
    state->samples[channel].nativeWord18 = (uint32_t)cacheIndex;
    if (state->reverbEnabled != 0) {
        operations->setSampleReverb(operations->userData, handle,
            state->reverbLevel, state->reverbReflectTime,
            state->reverbDecayTime);
    } else {
        operations->setSampleReverb(operations->userData, handle, 0, 0, 0);
    }
    operations->startSample(operations->userData, handle);
    return channel;
}
