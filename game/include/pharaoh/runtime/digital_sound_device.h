#ifndef PHARAOH_RUNTIME_DIGITAL_SOUND_DEVICE_H
#define PHARAOH_RUNTIME_DIGITAL_SOUND_DEVICE_H

#include <stdint.h>

typedef struct PharaohDigitalSoundWaveFormat {
    uint16_t format_tag;
    uint16_t channel_count;
    uint32_t samples_per_second;
    uint32_t average_bytes_per_second;
    uint16_t block_align;
    uint16_t bits_per_sample;
} PharaohDigitalSoundWaveFormat;

/* The OSVERSIONINFOA record 0x0055E6C4 passes to GetVersionExA. */
typedef struct PharaohDigitalSoundVersionInfo {
    uint32_t size;
    uint32_t major_version;
    uint32_t minor_version;
    uint32_t build_number;
    uint32_t platform_id;
    char service_pack[128];
} PharaohDigitalSoundVersionInfo;

typedef struct PharaohDigitalSoundSample {
    /* The native reset writes ten dwords; their individual meanings remain
       unresolved, so retain their observed positional identity. */
    uint32_t native_word_00;
    uint32_t native_word_04;
    uint32_t native_word_08;
    uint32_t native_word_0c;
    uint32_t native_word_10;
    uint32_t native_word_14;
    uint32_t native_word_18;
    uint32_t native_word_1c;
    uint32_t native_word_20;
    uint32_t native_word_24;
} PharaohDigitalSoundSample;

typedef struct PharaohDigitalSoundCacheEntry {
    int32_t file_id;
    uint32_t locked_data;
    int32_t active_references;
} PharaohDigitalSoundCacheEntry;

typedef struct PharaohDigitalSoundFileEntry {
    const char *name;
    uint32_t reserved;
} PharaohDigitalSoundFileEntry;

typedef struct PharaohDigitalSoundRequest {
    int32_t owner;
    int32_t file_id;
    int32_t volume;
    int32_t pan;
    int32_t loop_count;
} PharaohDigitalSoundRequest;

/* Fields used by the native 0x0055E6C4 sound object. Opaque byte ranges
   preserve the observed offsets without assigning names to unrelated state. */
typedef struct PharaohDigitalSoundDeviceState {
    uint32_t reserved_000;
    int32_t sound_file_count;
    PharaohDigitalSoundFileEntry *sound_files;
    uint32_t sound_defaults[26][3];  /* copied from the constructor's table argument */
    /* Set to 1 and -1 by the constructor 0x0055E38B (0x0055E524/0x0055E531);
       no other instruction in 0x0055C000-0x00560000 addresses them. */
    uint32_t constructed_flag;
    uint32_t constructed_marker;
    int32_t stream_music_volume;
    int32_t sample_volume;
    int32_t stream_speech_volume;
    int32_t stream_city_volume;
    uint8_t opaque_15c_to_167[0x0c];
    uint32_t reverb_enabled;
    uint32_t reverb_level;
    uint32_t reverb_reflect_time;
    uint32_t reverb_decay_time;
    uint32_t wave_device;
    PharaohDigitalSoundWaveFormat wave_format;
    int32_t sample_rate;
    int32_t bits_per_sample_source;
    int32_t channels;
    int32_t sample_count;
    uint32_t *sample_handles;
    uint32_t *auxiliary_handles;
    uint32_t reserved_1a4;
    PharaohDigitalSoundSample *samples;
    PharaohDigitalSoundCacheEntry *cache_entries;
    uint8_t opaque_1b0_to_1d7[0x28];
    uint32_t stream_handles[3];
    int32_t spatial_sample_count;
    uint32_t spatial_device;
    uint32_t eax_supported;
    uint32_t *spatial_sample_handles;
    PharaohDigitalSoundSample *spatial_samples;
    PharaohDigitalSoundCacheEntry *spatial_cache_entries;
    uint32_t eax_environment;
    uint32_t sound_disabled;
} PharaohDigitalSoundDeviceState;

typedef struct PharaohDigitalSoundDeviceOperations {
    void *user_data;
    int32_t (*get_windows_version)(void *user_data,
        PharaohDigitalSoundVersionInfo *info); /* GetVersionExA, IAT 0x0056F124 */
    void (*ail_startup)(void *user_data); /* IAT 0x0056F2DC */
    int32_t (*ail_set_preference)(void *user_data,
        uint32_t preference_id, uint32_t value); /* IAT 0x0056F2E0 */
    int32_t (*wave_out_open)(void *user_data, uint32_t *wave_device,
        uint32_t device_id, uint32_t flags,
        const PharaohDigitalSoundWaveFormat *format); /* IAT 0x0056F2E4 */
    void (*output_debug_string)(void *user_data, const char *message); /* OutputDebugStringA, IAT 0x0056F0F8 */
    void (*end_sample)(void *user_data, uint32_t sample_handle); /* IAT 0x0056F2CC */
    void (*end_spatial_sample)(void *user_data, uint32_t sample_handle); /* IAT 0x0056F2C8 */
    void *(*allocate_bytes)(void *user_data, uint32_t byte_count); /* operator new 0x00561A1D */
    void (*deallocate_bytes)(void *user_data, void *allocation); /* operator delete 0x00561A2B */
    uint32_t (*allocate_sample_handle)(void *user_data,
        uint32_t wave_device); /* IAT 0x0056F2F4 */
    void (*release_sample_handle)(void *user_data, uint32_t sample_handle); /* IAT 0x0056F2F0 */
    void (*free_locked_memory)(void *user_data, uint32_t locked_data); /* IAT 0x0056F308 */
    int32_t (*sample_status)(void *user_data, uint32_t sample_handle); /* IAT 0x0056F2C0 */
    uint32_t (*file_read)(void *user_data, const char *name, uint32_t flags); /* IAT 0x0056F2B4 */
    void (*initialize_sample)(void *user_data, uint32_t sample_handle); /* IAT 0x0056F2B8 */
    void (*set_sample_file)(void *user_data, uint32_t sample_handle,
        uint32_t locked_data, uint32_t flags); /* IAT 0x0056F2BC */
    void (*set_sample_loop_count)(void *user_data, uint32_t sample_handle,
        uint32_t loop_count); /* IAT 0x0056F2A0 */
    void (*set_sample_pan)(void *user_data, uint32_t sample_handle,
        uint32_t pan); /* IAT 0x0056F2A4 */
    void (*set_sample_volume)(void *user_data, uint32_t sample_handle,
        uint32_t volume); /* IAT 0x0056F2F8 */
    void (*set_sample_reverb)(void *user_data, uint32_t sample_handle,
        uint32_t level, uint32_t reflect_time, uint32_t decay_time); /* IAT 0x0056F2FC */
    void (*start_sample)(void *user_data, uint32_t sample_handle); /* IAT 0x0056F2B0 */
} PharaohDigitalSoundDeviceOperations;

/* AIL_sample_loop_count, IAT 0x0056F2C4. */
typedef int32_t (*PharaohDigitalSoundLoopCountFunction)(
    void *user_data, uint32_t sample_handle);

typedef struct PharaohDigitalSoundDeviceContext {
    PharaohDigitalSoundDeviceState *state;
    const PharaohDigitalSoundDeviceOperations *operations;
} PharaohDigitalSoundDeviceContext;

/* Native entry 0x0055E5D2: resets one ten-dword sample record. */
void pharaoh_digital_sound_sample_reset(
    PharaohDigitalSoundDeviceState *state, int32_t sample_index);
void pharaoh_digital_sound_set_sample_volume(
    PharaohDigitalSoundDeviceState *state, int32_t volume);

/* Native entry 0x0055EC7C: stop sample and spatial-sample ranges unless the
   native sound-disabled field is set. */
void pharaoh_digital_sound_stop_all(
    PharaohDigitalSoundDeviceState *state,
    const PharaohDigitalSoundDeviceOperations *operations);
int32_t pharaoh_digital_sound_stop_sample(
    PharaohDigitalSoundDeviceState *state, int32_t sample_index,
    const PharaohDigitalSoundDeviceOperations *operations); /* 0x0055EB99 */
int32_t pharaoh_digital_sound_stop_spatial_sample(
    PharaohDigitalSoundDeviceState *state, int32_t sample_index,
    const PharaohDigitalSoundDeviceOperations *operations); /* 0x0055EBD4 */
int32_t pharaoh_digital_sound_stop_looping_samples(
    PharaohDigitalSoundDeviceState *state,
    const PharaohDigitalSoundDeviceOperations *operations,
    PharaohDigitalSoundLoopCountFunction sample_loop_count,
    void *loop_count_user_data); /* 0x0055EC0F */

/* Native entry 0x0055DEA2: replace the device's four sample-pool arrays. */
int32_t pharaoh_digital_sound_pool_resize(
    PharaohDigitalSoundDeviceState *state, int32_t requested_sample_count,
    const PharaohDigitalSoundDeviceOperations *operations);

/* Native entry 0x0055E6C4: OS gate, Miles setup, wave format, wave output,
   five-sample pool, and cache initialization. */
int32_t pharaoh_digital_sound_device_initialize(
    const PharaohDigitalSoundDeviceContext *context);

/* Complete C translations of native sample-cache/playback entries. */
void pharaoh_digital_sound_refresh_cache_references(
    PharaohDigitalSoundDeviceState *state,
    const PharaohDigitalSoundDeviceOperations *operations); /* 0x0055ECF3 */
int32_t pharaoh_digital_sound_find_available_channel(
    const PharaohDigitalSoundDeviceState *state,
    const PharaohDigitalSoundDeviceOperations *operations); /* 0x0055F02D */
int32_t pharaoh_digital_sound_find_cached_sample(
    const PharaohDigitalSoundDeviceState *state,
    const PharaohDigitalSoundRequest *request); /* 0x0055F07F */
int32_t pharaoh_digital_sound_find_channel_by_file_id(
    const PharaohDigitalSoundDeviceState *state,
    int32_t file_id); /* 0x0055EFDC */
void pharaoh_digital_sound_spatial_sample_reset(
    PharaohDigitalSoundDeviceState *state,
    int32_t sample_index); /* 0x0055FA1C */
int32_t pharaoh_digital_sound_find_cached_spatial_sample(
    const PharaohDigitalSoundDeviceState *state,
    const PharaohDigitalSoundRequest *request); /* 0x0055FB6F */
int32_t pharaoh_digital_sound_load_sample_cache(
    PharaohDigitalSoundDeviceState *state,
    const PharaohDigitalSoundDeviceOperations *operations,
    const PharaohDigitalSoundRequest *request, int32_t channel); /* 0x0055EDD0 */
int32_t pharaoh_digital_sound_play_sample(
    PharaohDigitalSoundDeviceState *state,
    const PharaohDigitalSoundDeviceOperations *operations,
    const PharaohDigitalSoundRequest *request); /* 0x0055F0E8 */

#endif
