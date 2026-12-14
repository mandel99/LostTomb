#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "runtime/DigitalSoundStream.h"
#include "runtime/SoundEffectRequest.h"

typedef struct WindowsSound {
    HMODULE module;
    int32_t ready;
    DigitalSoundDeviceState state;
    DigitalSoundDeviceOperations deviceOperations;
    DigitalSoundStreamCloseOperations streamOperations;
    void *buttonData;
    int32_t (WINAPI *startup)(void);
    void (WINAPI *shutdown)(void);
    int32_t (WINAPI *preference)(uint32_t, uint32_t);
    int32_t (WINAPI *waveOpen)(uint32_t *, void *, uint32_t,
        const DigitalSoundWaveFormat *);
    void (WINAPI *waveClose)(uint32_t);
    uint32_t (WINAPI *sampleAllocate)(uint32_t);
    void (WINAPI *sampleRelease)(uint32_t);
    void (WINAPI *sampleInit)(uint32_t);
    int32_t (WINAPI *sampleFile)(uint32_t, const void *, int32_t);
    void (WINAPI *sampleVolume)(uint32_t, int32_t);
    void (WINAPI *samplePan)(uint32_t, int32_t);
    void (WINAPI *sampleLoops)(uint32_t, int32_t);
    void (WINAPI *sampleStart)(uint32_t);
    uint32_t (WINAPI *sampleStatus)(uint32_t);
    void (WINAPI *sampleEnd)(uint32_t);
    void (WINAPI *spatialSampleEnd)(uint32_t);
    void *(WINAPI *fileRead)(const char *, int32_t);
    void (WINAPI *memoryFreeLocked)(void *);
    /* Native passes these reverb values as three unchanged DWORDs. */
    void (WINAPI *sampleReverb)(uint32_t, uint32_t, uint32_t, uint32_t);
    void (WINAPI *streamClose)(uint32_t);
    uint32_t (WINAPI *streamOpen)(uint32_t, const char *, int32_t);
    int32_t (WINAPI *streamStatus)(uint32_t);
    int32_t (WINAPI *streamVolume)(uint32_t);
    void (WINAPI *streamSetVolume)(uint32_t, int32_t);
    void (WINAPI *streamLoops)(uint32_t, uint32_t);
    void (WINAPI *streamStart)(uint32_t);
} WindowsSound;

int32_t WindowsSoundOpen(WindowsSound *sound);
void WindowsSoundClose(WindowsSound *sound);
void WindowsSoundButton(WindowsSound *sound, int32_t volume);
void WindowsSoundMenuMusic(WindowsSound *sound,
    int32_t enabled, int32_t volume);
/* Uses the actual scene flags/file IDs/volume and the real Miles sample
 * player. The caller's sound file table must belong to sound->state. */
void WindowsSoundEffect(WindowsSound *sound,
    SoundEffectRequestState *requestState, int32_t effectSlot);
