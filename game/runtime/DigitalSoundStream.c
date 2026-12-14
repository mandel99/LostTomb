#include "runtime/DigitalSoundStream.h"

#include <stddef.h>

_Static_assert(offsetof(DigitalSoundDeviceState, streamHandles) == 0x1d8,
    "Native sound stream handles offset");
_Static_assert(offsetof(DigitalSoundDeviceState, streamMusicVolume) == 0x14c,
    "Native music stream volume offset");
_Static_assert(offsetof(DigitalSoundDeviceState, streamSpeechVolume) == 0x154,
    "Native speech stream volume offset");
_Static_assert(offsetof(DigitalSoundDeviceState, streamCityVolume) == 0x158,
    "Native city stream volume offset");

void DigitalSoundStreamClose(
    DigitalSoundDeviceState *state, uint32_t streamIndex,
    const DigitalSoundStreamCloseOperations *operations)
{
    if (state->soundDisabled == 0) {
        operations->ailCloseStream(operations->userData,
            state->streamHandles[streamIndex]);
        state->streamHandles[streamIndex] = 0;
    }
}

int32_t DigitalSoundStreamIsPlaying(
    const DigitalSoundDeviceState *state, uint32_t streamIndex,
    const DigitalSoundStreamCloseOperations *operations)
{
    if (state->soundDisabled != 0 || state->streamHandles[streamIndex] == 0) {
        return 0;
    }
    return operations->ailStreamStatus(operations->userData,
        state->streamHandles[streamIndex]) == 4;
}

int32_t DigitalSoundStreamGetVolume(
    const DigitalSoundDeviceState *state, uint32_t streamIndex,
    const DigitalSoundStreamCloseOperations *operations)
{
    if (state->soundDisabled != 0 || state->streamHandles[streamIndex] == 0) {
        return 0;
    }
    return operations->ailStreamVolume(operations->userData,
        state->streamHandles[streamIndex]);
}

void DigitalSoundStreamSetVolume(
    const DigitalSoundDeviceState *state, uint32_t streamIndex,
    int32_t volume, const DigitalSoundStreamCloseOperations *operations)
{
    if (state->soundDisabled == 0 && state->streamHandles[streamIndex] != 0) {
        operations->ailSetStreamVolume(operations->userData,
            state->streamHandles[streamIndex], volume);
    }
}

static void SetStoredStreamVolume(DigitalSoundDeviceState *state,
    int32_t *storedVolume, uint32_t streamIndex, int32_t volume,
    const DigitalSoundStreamCloseOperations *operations)
{
    *storedVolume = volume;
    if (state->soundDisabled == 0 && state->streamHandles[streamIndex] != 0 &&
        operations->ailStreamStatus(operations->userData,
            state->streamHandles[streamIndex]) == 4) {
        operations->ailSetStreamVolume(operations->userData,
            state->streamHandles[streamIndex], volume);
    }
}

/* Complete C translation of Pharaoh.exe 0x0055F32F. */
void DigitalSoundSetSpeechVolume(
    DigitalSoundDeviceState *state, int32_t volume,
    const DigitalSoundStreamCloseOperations *operations)
{
    SetStoredStreamVolume(state, &state->streamSpeechVolume, 1, volume,
        operations);
}

/* Complete C translation of Pharaoh.exe 0x0055F38D. */
void DigitalSoundSetMusicVolume(
    DigitalSoundDeviceState *state, int32_t volume,
    const DigitalSoundStreamCloseOperations *operations)
{
    SetStoredStreamVolume(state, &state->streamMusicVolume, 0, volume,
        operations);
}

/* Complete C translation of Pharaoh.exe 0x0055F3EB. */
void DigitalSoundSetCityVolume(
    DigitalSoundDeviceState *state, int32_t volume,
    const DigitalSoundStreamCloseOperations *operations)
{
    SetStoredStreamVolume(state, &state->streamCityVolume, 2, volume,
        operations);
}

int32_t DigitalSoundStreamPlay(
    DigitalSoundDeviceState *state, const char *filename,
    uint32_t streamIndex, uint32_t loops,
    const DigitalSoundStreamCloseOperations *operations)
{
    if (streamIndex >= 3) {
        return -1;
    }
    if (state->soundDisabled != 0) {
        return 1;
    }

    if (state->streamHandles[streamIndex] != 0) {
        operations->ailCloseStream(operations->userData,
            state->streamHandles[streamIndex]);
        state->streamHandles[streamIndex] = 0;
    }

    const uint32_t handle = operations->ailOpenStream(operations->userData,
        state->waveDevice, filename, 0);
    state->streamHandles[streamIndex] = handle;
    if (handle != 0) {
        const int32_t volume = streamIndex == 1 ?
            state->streamSpeechVolume : streamIndex == 2 ?
            state->streamCityVolume : state->streamMusicVolume;
        operations->ailSetStreamLoopCount(operations->userData,
            handle, loops);
        operations->ailSetStreamVolume(operations->userData,
            handle, volume);
        operations->ailStartStream(operations->userData, handle);
    }
    return 1;
}
