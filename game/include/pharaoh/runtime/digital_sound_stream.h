#ifndef PHARAOH_RUNTIME_DIGITAL_SOUND_STREAM_H
#define PHARAOH_RUNTIME_DIGITAL_SOUND_STREAM_H

#include <stdint.h>
#include "pharaoh/runtime/digital_sound_device.h"

typedef struct PharaohDigitalSoundStreamCloseOperations {
    void *user_data;
    /* _AIL_close_stream@4, IAT 0x0056F2D0 */
    void (*ail_close_stream)(void *user_data, uint32_t stream_handle);
    /* _AIL_stream_status@4, IAT 0x0056F298 */
    int32_t (*ail_stream_status)(void *user_data, uint32_t stream_handle);
    /* _AIL_stream_volume@4, IAT 0x0056F28C */
    int32_t (*ail_stream_volume)(void *user_data, uint32_t stream_handle);
    /* _AIL_set_stream_volume@8, IAT 0x0056F29C */
    void (*ail_set_stream_volume)(void *user_data, uint32_t stream_handle,
                                   int32_t volume);
    /* _AIL_open_stream@12, IAT 0x0056F290 */
    uint32_t (*ail_open_stream)(void *user_data, uint32_t wave_device,
                                const char *filename, int32_t flags);
    /* _AIL_set_stream_loop_count@8, IAT 0x0056F300 */
    void (*ail_set_stream_loop_count)(void *user_data,
                                      uint32_t stream_handle, uint32_t loops);
    /* _AIL_start_stream@4, IAT 0x0056F304 */
    void (*ail_start_stream)(void *user_data, uint32_t stream_handle);
} PharaohDigitalSoundStreamCloseOperations;

/* Native entry 0x0055F561. The caller supplies a native stream index. */
void pharaoh_digital_sound_stream_close(
    PharaohDigitalSoundDeviceState *state, uint32_t stream_index,
    const PharaohDigitalSoundStreamCloseOperations *operations);

/* Native entries 0x0055F5A1, 0x0055F5F4, 0x0055F639, 0x0055F449. */
int32_t pharaoh_digital_sound_stream_is_playing(
    const PharaohDigitalSoundDeviceState *state, uint32_t stream_index,
    const PharaohDigitalSoundStreamCloseOperations *operations);
int32_t pharaoh_digital_sound_stream_get_volume(
    const PharaohDigitalSoundDeviceState *state, uint32_t stream_index,
    const PharaohDigitalSoundStreamCloseOperations *operations);
void pharaoh_digital_sound_stream_set_volume(
    const PharaohDigitalSoundDeviceState *state, uint32_t stream_index,
    int32_t volume, const PharaohDigitalSoundStreamCloseOperations *operations);
void pharaoh_digital_sound_set_speech_volume(
    PharaohDigitalSoundDeviceState *state, int32_t volume,
    const PharaohDigitalSoundStreamCloseOperations *operations); /* 0x0055F32F */
void pharaoh_digital_sound_set_music_volume(
    PharaohDigitalSoundDeviceState *state, int32_t volume,
    const PharaohDigitalSoundStreamCloseOperations *operations); /* 0x0055F38D */
void pharaoh_digital_sound_set_city_volume(
    PharaohDigitalSoundDeviceState *state, int32_t volume,
    const PharaohDigitalSoundStreamCloseOperations *operations); /* 0x0055F3EB */
int32_t pharaoh_digital_sound_stream_play(
    PharaohDigitalSoundDeviceState *state, const char *filename,
    uint32_t stream_index, uint32_t loops,
    const PharaohDigitalSoundStreamCloseOperations *operations);

#endif
