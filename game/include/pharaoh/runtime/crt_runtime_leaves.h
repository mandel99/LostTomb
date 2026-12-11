#ifndef PHARAOH_RUNTIME_CRT_RUNTIME_LEAVES_H
#define PHARAOH_RUNTIME_CRT_RUNTIME_LEAVES_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/runtime/crt_iostream.h"
#include "pharaoh/runtime/crt_lowio.h"

typedef int32_t (*PharaohCrtIntCallback)(void *context);
typedef void (*PharaohCrtVoidCallback)(void *context);
typedef void (*PharaohCrtFreeCallback)(void *context, void *pointer);

/* Per-sample 3D state (0x28 bytes) and cache entry (0x0C bytes) of the
   native sound manager object. */
typedef struct PharaohCrtSpatialSample {
    uint8_t reserved_00[0x18];
    int32_t cache_index;
    uint8_t reserved_1c[0x0c];
} PharaohCrtSpatialSample;

typedef struct PharaohCrtSpatialCacheEntry {
    uint8_t reserved_00[8];
    int32_t users;
} PharaohCrtSpatialCacheEntry;

/* The 3D part of the native sound manager object (ECX receiver). */
typedef struct PharaohCrtSpatialRuntime {
    uint8_t reserved_000[0x1e4];
    int32_t sample_count;
    void *provider;
    void *provider_ready;
    void **sample_handles;
    PharaohCrtSpatialSample *samples;
    PharaohCrtSpatialCacheEntry *cache_entries;
    int32_t environment;
    int32_t disabled;
} PharaohCrtSpatialRuntime;

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(PharaohCrtSpatialSample) == 0x28 &&
    offsetof(PharaohCrtSpatialSample, cache_index) == 0x18 &&
    sizeof(PharaohCrtSpatialCacheEntry) == 0x0c &&
    offsetof(PharaohCrtSpatialRuntime, sample_count) == 0x1e4 &&
    offsetof(PharaohCrtSpatialRuntime, provider_ready) == 0x1ec &&
    offsetof(PharaohCrtSpatialRuntime, cache_entries) == 0x1f8 &&
    offsetof(PharaohCrtSpatialRuntime, disabled) == 0x200,
    "native sound manager 3D fields");
#endif

/* The Miles 3D imports the native calls through its IAT. Their F32 operands
   are forwarded as binary32 bit patterns, as the native copies the DWORDs. */
typedef struct PharaohCrtSpatialOperations {
    void *context;
    int32_t (*sample_status)(void *context, void *sample); /* IAT 0x0056F27C */
    void (*set_position)(void *context, void *sample,
        uint32_t x, uint32_t y, uint32_t z); /* IAT 0x0056F268 */
    void (*set_orientation)(void *context, void *sample,
        uint32_t forward_x, uint32_t forward_y, uint32_t forward_z,
        uint32_t up_x, uint32_t up_y, uint32_t up_z); /* IAT 0x0056F2A8 */
    void (*update_position)(void *context, void *sample,
        uint32_t milliseconds); /* IAT 0x0056F294 */
    void (*set_provider_preference)(void *context, void *provider,
        const char *name, const int32_t *value); /* IAT 0x0056F270 */
    const char *environment_preference; /* 0x006047E8, "EAX environment selection" */
} PharaohCrtSpatialOperations;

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

/* The atexit table: begin and next pointers; its capacity is the heap
   block size, which grows by four entries through realloc. */
typedef struct PharaohCrtExitRegistry {
    uintptr_t *begin;
    uintptr_t *next;
    size_t (*block_size)(void *block);
    void *(*resize)(void *block, size_t size);
} PharaohCrtExitRegistry;

typedef struct PharaohCrtLowioLeafRecord {
    intptr_t handle;
    uint8_t flags;
    uint8_t pipe_character;
    uint16_t reserved;
} PharaohCrtLowioLeafRecord;

/* _commit context: the descriptor table and errno globals, plus the two
   imports the native calls after resolving the OS handle. */
typedef struct PharaohCrtLowioLeafState {
    PharaohCrtLowioState *lowio;
    void *context;
    int32_t (*flush_buffers)(void *context, uint32_t handle); /* FlushFileBuffers, IAT 0x0056F088 */
    uint32_t (*last_error)(void *context); /* GetLastError, IAT 0x0056F100 */
} PharaohCrtLowioLeafState;

/* The native 0x20-byte FILE record (stdout 0x006049C0, stderr 0x006049E0,
   pool entries allocated with 0x20 bytes by 00564A39). */
typedef struct PharaohCrtFileLeaf {
    uint8_t *current;
    int32_t count;
    uint8_t *base;
    uint32_t flags;
    uint32_t descriptor;
    uint32_t character_buffer;
    int32_t buffer_size;
    char *temporary_name;
} PharaohCrtFileLeaf;

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(PharaohCrtFileLeaf) == 0x20, "native FILE size");
_Static_assert(offsetof(PharaohCrtFileLeaf, temporary_name) == 0x1c,
    "native FILE temporary-name offset");
#endif

/* The buffer flush 00562C25 calls the low-level write 005664D5 directly. */
typedef struct PharaohCrtFileWriteContext {
    void *user_data;
    int32_t (*write_bytes)(void *user_data, uint32_t descriptor,
        const uint8_t *bytes, int32_t count); /* 0x005664D5 */
} PharaohCrtFileWriteContext;

typedef struct PharaohCrtTypeInfoLeaf {
    uintptr_t vtable;
    char *name;
} PharaohCrtTypeInfoLeaf;

void pharaoh_crt_spatial_refresh_cache_users(PharaohCrtSpatialRuntime *runtime,
    const PharaohCrtSpatialOperations *o); /* 0x0055FBD8 */
void pharaoh_crt_spatial_set_environment(PharaohCrtSpatialRuntime *runtime,
    const PharaohCrtSpatialOperations *o, int32_t value); /* 0x0055FEC8 */
void pharaoh_crt_spatial_set_position(PharaohCrtSpatialRuntime *runtime,
    const PharaohCrtSpatialOperations *o, int32_t index,
    uint32_t x, uint32_t y, uint32_t z); /* 0x00560113 */
void pharaoh_crt_spatial_set_orientation(PharaohCrtSpatialRuntime *runtime,
    const PharaohCrtSpatialOperations *o, int32_t index,
    uint32_t forward_x, uint32_t forward_y, uint32_t forward_z,
    uint32_t up_x, uint32_t up_y, uint32_t up_z); /* 0x00560150 */
void pharaoh_crt_spatial_update_active(PharaohCrtSpatialRuntime *runtime,
    const PharaohCrtSpatialOperations *o); /* 0x00560199 */
/* ios::~ios and ios::init: an owned buffer is deleted through its virtual
   scalar deleting destructor. */
void pharaoh_crt_ios_destroy(PharaohCrtIos *ios);                                  /* 0x00560648 */
void pharaoh_crt_ios_init(PharaohCrtIos *ios, PharaohCrtStreambuf *buffer);        /* 0x00560671 */
/* streambuf::sputc, ostream::opfx and ostream::flush over the native objects. */
int32_t pharaoh_crt_streambuf_put(PharaohCrtStreambuf *buffer, int32_t character); /* 0x00560B2A */
int32_t pharaoh_crt_ostream_prefix(PharaohCrtOstream *stream);                     /* 0x00560BFD */
PharaohCrtOstream *pharaoh_crt_ostream_flush(PharaohCrtOstream *stream);           /* 0x00560CCF */
void pharaoh_crt_byte_stream_destroy(PharaohCrtByteStream *stream,
    uintptr_t stream_vtable, PharaohCrtFreeCallback release, void *context);
int32_t pharaoh_crt_byte_stream_write(PharaohCrtStreambuf *stream,
    const uint8_t *bytes, int32_t count);
int32_t pharaoh_crt_streambuf_putback(PharaohCrtStreambuf *buffer, char character); /* 0x00561178 */
int32_t pharaoh_crt_runtime_initialize(PharaohCrtVoidCallback bind_formats,
    PharaohCrtIntCallback detect_cpu, PharaohCrtIntCallback initialize_control,
    int32_t *floating_point_present, void *context);
/* Returns the stored callback, or 0 when the table cannot grow. */
uintptr_t pharaoh_crt_exit_registry_append(PharaohCrtExitRegistry *registry, uintptr_t callback);
int32_t pharaoh_crt_register_exit_callback(PharaohCrtExitRegistry *registry, uintptr_t callback);
int32_t pharaoh_crt_drive_is_valid(uint32_t drive_index,
    int32_t (*drive_type)(void *context, const char root[4]), void *context);
int32_t pharaoh_crt_flush_descriptor(PharaohCrtLowioLeafState *state, uint32_t descriptor);
int32_t pharaoh_crt_flush_stream(PharaohCrtLowioLeafState *lowio,
    PharaohCrtFileLeaf *stream, const PharaohCrtFileWriteContext *writer);
int32_t pharaoh_crt_flush_file_buffer(PharaohCrtFileLeaf *stream,
    const PharaohCrtFileWriteContext *writer);
void pharaoh_crt_type_info_destroy(PharaohCrtTypeInfoLeaf *info,
    uintptr_t type_info_vtable, PharaohCrtFreeCallback release, void *context);
PharaohCrtTypeInfoLeaf *pharaoh_crt_type_info_scalar_delete(PharaohCrtTypeInfoLeaf *info,
    uint8_t flags, uintptr_t type_info_vtable,
    PharaohCrtFreeCallback release, void *context);
uint32_t pharaoh_crt_cpu_feature_fallback(void);
uint32_t pharaoh_crt_detect_floating_point(void);
void pharaoh_crt_move_string_by(char *text, size_t offset);
struct PharaohLowioWriteLive;
/* 0x00565307: native (value, FILE, written); flush is the C-only binding of
   _flsbuf 0x00564AB1. */
void pharaoh_crt_output_character(uint32_t value, PharaohCrtFileLeaf *stream,
    int32_t *written, const struct PharaohLowioWriteLive *flush);

#endif
