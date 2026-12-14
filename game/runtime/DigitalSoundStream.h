#pragma once

#include <stdint.h>
#include "runtime/DigitalSoundDevice.h"

typedef struct DigitalSoundStreamCloseOperations {
    void *userData;
    /* _AIL_close_stream@4, IAT 0x0056F2D0 */
    void (*ailCloseStream)(void *userData, uint32_t streamHandle);
    /* _AIL_stream_status@4, IAT 0x0056F298 */
    int32_t (*ailStreamStatus)(void *userData, uint32_t streamHandle);
    /* _AIL_stream_volume@4, IAT 0x0056F28C */
    int32_t (*ailStreamVolume)(void *userData, uint32_t streamHandle);
    /* _AIL_set_stream_volume@8, IAT 0x0056F29C */
    void (*ailSetStreamVolume)(void *userData, uint32_t streamHandle,
                                   int32_t volume);
    /* _AIL_open_stream@12, IAT 0x0056F290 */
    uint32_t (*ailOpenStream)(void *userData, uint32_t waveDevice,
                                const char *filename, int32_t flags);
    /* _AIL_set_stream_loop_count@8, IAT 0x0056F300 */
    void (*ailSetStreamLoopCount)(void *userData,
                                      uint32_t streamHandle, uint32_t loops);
    /* _AIL_start_stream@4, IAT 0x0056F304 */
    void (*ailStartStream)(void *userData, uint32_t streamHandle);
} DigitalSoundStreamCloseOperations;

/* Native entry 0x0055F561. The caller supplies a native stream index. */
void DigitalSoundStreamClose(
    DigitalSoundDeviceState *state, uint32_t streamIndex,
    const DigitalSoundStreamCloseOperations *operations);

/* Native entries 0x0055F5A1, 0x0055F5F4, 0x0055F639, 0x0055F449. */
int32_t DigitalSoundStreamIsPlaying(
    const DigitalSoundDeviceState *state, uint32_t streamIndex,
    const DigitalSoundStreamCloseOperations *operations);
int32_t DigitalSoundStreamGetVolume(
    const DigitalSoundDeviceState *state, uint32_t streamIndex,
    const DigitalSoundStreamCloseOperations *operations);
void DigitalSoundStreamSetVolume(
    const DigitalSoundDeviceState *state, uint32_t streamIndex,
    int32_t volume, const DigitalSoundStreamCloseOperations *operations);
void DigitalSoundSetSpeechVolume(
    DigitalSoundDeviceState *state, int32_t volume,
    const DigitalSoundStreamCloseOperations *operations); /* 0x0055F32F */
void DigitalSoundSetMusicVolume(
    DigitalSoundDeviceState *state, int32_t volume,
    const DigitalSoundStreamCloseOperations *operations); /* 0x0055F38D */
void DigitalSoundSetCityVolume(
    DigitalSoundDeviceState *state, int32_t volume,
    const DigitalSoundStreamCloseOperations *operations); /* 0x0055F3EB */
int32_t DigitalSoundStreamPlay(
    DigitalSoundDeviceState *state, const char *filename,
    uint32_t streamIndex, uint32_t loops,
    const DigitalSoundStreamCloseOperations *operations);
