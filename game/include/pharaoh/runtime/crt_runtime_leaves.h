#ifndef PHARAOH_RUNTIME_CRT_RUNTIME_LEAVES_H
#define PHARAOH_RUNTIME_CRT_RUNTIME_LEAVES_H

#include <stddef.h>
#include <stdint.h>

typedef int32_t (*PharaohCrtIntCallback)(void *context);
typedef void (*PharaohCrtVoidCallback)(void *context);
typedef void (*PharaohCrtFreeCallback)(void *context, void *pointer);

typedef struct PharaohCrtSpatialRuntime {
    int32_t disabled;
    int32_t sample_count;
    void **sample_handles;
    int32_t *sample_cache_indices;
    int32_t cache_count;
    int32_t *cache_users;
    int32_t environment;
    void *provider;
    void *provider_attribute;
    int32_t (*sample_status)(void *context, void *sample);
    void (*set_position)(void *context, void *sample, int32_t x, int32_t y, int32_t z);
    void (*set_orientation)(void *context, void *sample, const int32_t values[6]);
    void (*update_position)(void *context, void *sample, int32_t milliseconds);
    void (*set_provider_preference)(void *context, void *provider,
        void *attribute, const int32_t *value);
    void *context;
} PharaohCrtSpatialRuntime;

typedef struct PharaohCrtIosLeaf {
    uintptr_t vtable;
    void *stream_buffer;
    uint32_t state_flags;
    uint32_t output_width;
    uint32_t owns_stream_buffer;
} PharaohCrtIosLeaf;

typedef struct PharaohCrtByteStream {
    uintptr_t vtable;
    uint32_t buffer_owned;
    uint32_t character_mode;
    int32_t state;
    uint8_t *buffer_begin;
    uint8_t *write_begin;
    uint8_t *write_current;
    uint8_t *buffer_end;
    uint32_t reserved_20;
    uint8_t *read_begin;
    uint8_t *read_current;
    uint8_t *read_end;
    int32_t (*write_one)(void *context, uint32_t value);
    int32_t (*sync)(void *context);
    void *context;
} PharaohCrtByteStream;

typedef struct PharaohCrtExitRegistry {
    uintptr_t *begin;
    uintptr_t *next;
    size_t capacity;
    uintptr_t *(*resize)(void *context, uintptr_t *old_values,
        size_t new_capacity);
    void *context;
} PharaohCrtExitRegistry;

typedef struct PharaohCrtLowioLeafRecord {
    intptr_t handle;
    uint8_t flags;
    uint8_t pipe_character;
    uint16_t reserved;
} PharaohCrtLowioLeafRecord;

typedef struct PharaohCrtLowioLeafState {
    PharaohCrtLowioLeafRecord **blocks;
    uint32_t capacity;
    uint32_t *dos_error;
    int32_t *error_number;
    int32_t (*flush_handle)(void *context, intptr_t handle);
    void *context;
} PharaohCrtLowioLeafState;

typedef struct PharaohCrtFileLeaf {
    uint8_t *current;
    int32_t count;
    uint8_t *base;
    uint32_t flags;
    uint32_t descriptor;
    uint32_t character_buffer;
    int32_t buffer_size;
    int32_t (*write_bytes)(void *context, uint32_t descriptor,
        const uint8_t *bytes, int32_t count);
    void *context;
} PharaohCrtFileLeaf;

typedef struct PharaohCrtTypeInfoLeaf {
    uintptr_t vtable;
    char *name;
} PharaohCrtTypeInfoLeaf;

void pharaoh_crt_spatial_refresh_cache_users(PharaohCrtSpatialRuntime *runtime);
void pharaoh_crt_spatial_set_environment(PharaohCrtSpatialRuntime *runtime, int32_t value);
void pharaoh_crt_spatial_set_position(PharaohCrtSpatialRuntime *runtime, int32_t index,
    int32_t x, int32_t y, int32_t z);
void pharaoh_crt_spatial_set_orientation(PharaohCrtSpatialRuntime *runtime, int32_t index,
    const int32_t values[6]);
void pharaoh_crt_spatial_update_active(PharaohCrtSpatialRuntime *runtime);
void pharaoh_crt_ios_leaf_destroy(PharaohCrtIosLeaf *stream,
    uintptr_t ios_vtable, PharaohCrtVoidCallback release_stream, void *context);
void pharaoh_crt_ios_leaf_attach(PharaohCrtIosLeaf *stream, void *buffer,
    PharaohCrtVoidCallback release_stream, void *context);
uint32_t pharaoh_crt_byte_stream_put(PharaohCrtByteStream *stream, uint32_t value);
uint32_t pharaoh_crt_ios_prefix(PharaohCrtIosLeaf *stream,
    PharaohCrtByteStream *buffer);
PharaohCrtIosLeaf *pharaoh_crt_ios_sync(PharaohCrtIosLeaf *stream,
    PharaohCrtByteStream *buffer);
void pharaoh_crt_byte_stream_destroy(PharaohCrtByteStream *stream,
    uintptr_t stream_vtable, PharaohCrtFreeCallback release, void *context);
int32_t pharaoh_crt_byte_stream_write(PharaohCrtByteStream *stream,
    const uint8_t *bytes, int32_t count);
int32_t pharaoh_crt_byte_stream_putback(PharaohCrtByteStream *stream, uint8_t value,
    int32_t (*putback)(void *context, uint8_t value));
int32_t pharaoh_crt_runtime_initialize(PharaohCrtVoidCallback bind_formats,
    PharaohCrtIntCallback detect_cpu, PharaohCrtVoidCallback initialize_control,
    void *context);
int32_t pharaoh_crt_exit_registry_append(PharaohCrtExitRegistry *registry, uintptr_t callback);
int32_t pharaoh_crt_register_exit_callback(PharaohCrtExitRegistry *registry, uintptr_t callback);
int32_t pharaoh_crt_drive_is_valid(uint32_t drive_index,
    int32_t (*drive_type)(void *context, const char root[4]), void *context);
int32_t pharaoh_crt_flush_descriptor(PharaohCrtLowioLeafState *state, uint32_t descriptor);
int32_t pharaoh_crt_flush_stream(PharaohCrtLowioLeafState *lowio,
    PharaohCrtFileLeaf *stream);
int32_t pharaoh_crt_flush_file_buffer(PharaohCrtFileLeaf *stream);
void pharaoh_crt_type_info_destroy(PharaohCrtTypeInfoLeaf *info,
    uintptr_t type_info_vtable, PharaohCrtFreeCallback release, void *context);
PharaohCrtTypeInfoLeaf *pharaoh_crt_type_info_scalar_delete(PharaohCrtTypeInfoLeaf *info,
    uint8_t flags, uintptr_t type_info_vtable,
    PharaohCrtFreeCallback release, void *context);
uint32_t pharaoh_crt_cpu_feature_fallback(void);
uint32_t pharaoh_crt_detect_floating_point(PharaohCrtIntCallback detect, void *context);
void pharaoh_crt_move_string_by(char *text, size_t offset);
void pharaoh_crt_output_character(uint32_t value, uint8_t **cursor, int32_t *remaining,
    int32_t *written, int32_t (*overflow)(void *context, uint32_t value), void *context);

#endif
