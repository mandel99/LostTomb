#include "pharaoh/platform/windows_crt_runtime.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

_Static_assert(sizeof(PharaohCrtLowioLeafRecord) ==
    sizeof(PharaohCrtLowioRecord),
    "the descriptor allocator shares the lowio table 0x01266960");

/* The native tables are process globals and the open adapter 0x00568EC2 the
   save record takes carries no user pointer, so the one bound runtime is
   reachable from it. */
static PharaohWindowsCrtRuntime *bound_runtime;

static uint32_t runtime_last_error(void) { return (uint32_t)GetLastError(); }

static uint32_t open_last_error(void *user)
{ (void)user; return (uint32_t)GetLastError(); }

static int32_t runtime_write_file(uint32_t handle, const void *data,
    uint32_t bytes, uint32_t *written)
{
    DWORD done = 0;
    const BOOL result = WriteFile((HANDLE)(uintptr_t)handle, data,
        (DWORD)bytes, &done, NULL);
    *written = (uint32_t)done;
    return result != 0;
}

static int32_t runtime_read_file(uint32_t handle, void *data, uint32_t bytes,
    uint32_t *read_bytes)
{
    DWORD done = 0;
    const BOOL result = ReadFile((HANDLE)(uintptr_t)handle, data,
        (DWORD)bytes, &done, NULL);
    *read_bytes = (uint32_t)done;
    return result != 0;
}

static int32_t runtime_set_end_of_file(uint32_t handle)
{ return SetEndOfFile((HANDLE)(uintptr_t)handle) != 0; }

static uint32_t runtime_allocate_descriptor(void *user)
{
    PharaohWindowsCrtRuntime *const r = user;
    const int32_t fd = pharaoh_crt_allocate_descriptor(&r->descriptors);
    return fd < 0 ? UINT32_MAX : (uint32_t)fd;
}

static uint32_t runtime_create_file(void *user, const char *path,
    uint32_t access, uint32_t sharing, int32_t inherit, uint32_t disposition,
    uint32_t attributes)
{
    SECURITY_ATTRIBUTES security;
    (void)user;
    security.nLength = (DWORD)sizeof security;
    security.lpSecurityDescriptor = NULL;
    security.bInheritHandle = inherit != 0;
    return (uint32_t)(uintptr_t)CreateFileA(path, (DWORD)access,
        (DWORD)sharing, &security, (DWORD)disposition, (DWORD)attributes,
        NULL);
}

static uint32_t runtime_file_type(void *user, uint32_t handle)
{ (void)user; return (uint32_t)GetFileType((HANDLE)(uintptr_t)handle); }

static void runtime_close_handle(void *user, uint32_t handle)
{ (void)user; (void)CloseHandle((HANDLE)(uintptr_t)handle); }

static int32_t runtime_read_descriptor(void *user, uint32_t fd, void *data,
    uint32_t bytes)
{
    PharaohWindowsCrtRuntime *const r = user;
    return pharaoh_crt_read_descriptor_live(&r->read, fd, data, bytes);
}

static int32_t runtime_truncate_at(void *user, uint32_t fd, uint32_t length)
{
    PharaohWindowsCrtRuntime *const r = user;
    return pharaoh_crt_resize_file_live(&r->write, fd, (int32_t)length);
}

static int32_t runtime_open_descriptor(void *user, const char *path,
    uint32_t flags, int32_t sharing, uint32_t permissions)
{
    PharaohWindowsCrtRuntime *const r = user;
    return (int32_t)pharaoh_crt_open_shared_live(&r->open, path, flags,
        (uint32_t)sharing, permissions);
}

static void *runtime_allocate_stream(void *user, size_t bytes)
{
    PharaohWindowsCrtRuntime *const r = user;
    return pharaoh_crt_malloc(&r->heap, bytes);
}

static int32_t runtime_write_stream(void *user, uint32_t fd,
    const uint8_t *bytes, int32_t count)
{
    PharaohWindowsCrtRuntime *const r = user;
    return pharaoh_crt_write_descriptor_live(&r->write, fd, bytes,
        (uint32_t)count);
}

/* 0x0056917B, 0x005660ED, 0x00566014, 0x0056637D and 0x0056489E take no
   user pointer; like the open adapter they reach the bound runtime. */
static void runtime_allocate_buffer(PharaohCrtFileLeaf *file)
{
    (void)pharaoh_crt_allocate_file_buffer(&bound_runtime->stream_buffers,
        file);
}

static int32_t runtime_read_stream(uint32_t fd, uint8_t *data, int32_t bytes)
{
    return pharaoh_crt_read_descriptor_live(&bound_runtime->read, fd, data,
        (uint32_t)bytes);
}

static int32_t runtime_fill_stream(PharaohCrtFileLeaf *file)
{
    return (int32_t)pharaoh_crt_file_refill(&bound_runtime->stream_read,
        file);
}

static int32_t runtime_tell_stream(PharaohCrtFileLeaf *file)
{
    return pharaoh_crt_tell_stream_live(&bound_runtime->lowio, file);
}

static void runtime_release_stream_buffer(PharaohCrtFileLeaf *file)
{
    pharaoh_crt_release_file_buffer(&bound_runtime->small_heap, file);
}

/* The CRT start-up 0x0056372F: _nstream 0x01267AA0 becomes 512 and the
   first 20 table entries point at the static records 0x006049A0, whose
   stdin/stdout/stderr hold 0x101/2/2 with descriptors 0/1/2 until the
   missing standard handles of a GUI process turn them into -1. */
static void bind_streams(PharaohWindowsCrtRuntime *runtime)
{
    uint32_t index;

    for (index = 0; index < 20u; ++index)
        runtime->streams[index] = &runtime->standard_streams[index];
    runtime->standard_streams[0].current = runtime->standard_input_buffer;
    runtime->standard_streams[0].base = runtime->standard_input_buffer;
    runtime->standard_streams[0].flags = 0x101u;
    runtime->standard_streams[0].buffer_size = 0x1000;
    runtime->standard_streams[1].flags = 2u;
    runtime->standard_streams[2].flags = 2u;
    for (index = 0; index < 3u; ++index)
        runtime->standard_streams[index].descriptor = UINT32_MAX;
    /* 0x00604E70: handle -1, no flags, pipe character 0x0A. */
    runtime->invalid_record.handle = UINT32_MAX;
    runtime->invalid_record.reserved_05[0] = 0x0au;
    runtime->stream_pool = (PharaohLegacyStreamPool){ runtime->streams,
        512, runtime_allocate_stream, runtime };
    runtime->stream_mode = (PharaohCrtStreamModeContext){
        &runtime->stream_default_flags, &runtime->open_stream_count, runtime,
        runtime_open_descriptor };
    runtime->stream_open = (PharaohCrtStreamOpenContext){
        &runtime->stream_pool, &runtime->stream_mode };
    runtime->stream_writer = (PharaohCrtFileWriteContext){ runtime,
        runtime_write_stream };
    runtime->stream_buffers = (PharaohCrtBufferAllocation){
        &runtime->open_stream_count, &runtime->heap };
    runtime->stream_read = (PharaohCrtFileReadContext){ runtime->blocks,
        &runtime->invalid_record, runtime_allocate_buffer,
        runtime_read_stream };
    runtime->stream_operations = (PharaohCrtStreamOperationsLive){
        &runtime->lowio, &runtime->small_heap, runtime->errors->errno_value,
        runtime_fill_stream, runtime_tell_stream,
        runtime_release_stream_buffer, &runtime->stream_writer };
}

int32_t pharaoh_windows_crt_runtime_bind(PharaohWindowsCrtRuntime *runtime,
    PharaohCrtErrorState *errors)
{
    void *list;

    memset(runtime, 0, sizeof *runtime);
    runtime->errors = errors;
    runtime->lowio = (PharaohCrtLowioState){ runtime->blocks, 0, 0,
        errors->dos_error, errors->errno_value };
    /* 0x00604C54 holds 0x3f8 in the pinned executable: requests up to that
       size take the small-block heap, the rest the process heap. */
    runtime->small_threshold = 0x3f8u;
    runtime->process_heap = GetProcessHeap();
    /* The CRT reserves the small heap's header list before first use; its
       growth 0x00565AC4 reallocates this block and never allocates it. */
    runtime->header_capacity = 0x10u;
    list = HeapAlloc((HANDLE)runtime->process_heap, HEAP_ZERO_MEMORY,
        runtime->header_capacity * sizeof(PharaohCrtSmallHeapState));
    if (list == NULL) return 0;
    runtime->header_list = (uint32_t)(uintptr_t)list;
    /* 0x01266A6C is the allocator's round-robin cursor into that list, not a
       count: it starts at the list head, as it does after the CRT's own
       initialization. Leaving it zero makes 0x005657BB walk from address 0. */
    runtime->defer_scan = runtime->header_list;
    runtime->small_heap = (PharaohCrtSmallHeapFreeContext){
        &runtime->defer_group, &runtime->defer_scan, &runtime->header_defer,
        &runtime->header_count, &runtime->header_list, &runtime->process_heap
    };
    runtime->heap = (PharaohCrtHeapAllocContext){ &runtime->small_heap,
        &runtime->header_capacity, &runtime->small_threshold,
        &runtime->new_mode, &runtime->new_handler };
    runtime->descriptors = (PharaohCrtDescriptorAllocate){
        (PharaohCrtLowioLeafRecord **)(void *)runtime->blocks,
        &runtime->lowio.capacity, &runtime->heap };
    runtime->read = (PharaohLowioReadLive){ &runtime->lowio, errors,
        runtime_read_file, runtime_last_error };
    runtime->write = (PharaohLowioWriteLive){ &runtime->lowio, errors, NULL,
        NULL, NULL, NULL, NULL, runtime_write_file, runtime_last_error,
        runtime_set_end_of_file };
    runtime->open = (PharaohLowioOpenLive){ &runtime->lowio, errors,
        &runtime->default_mode, &runtime->creation_mask, runtime,
        runtime_allocate_descriptor, runtime_create_file, runtime_file_type,
        runtime_close_handle, open_last_error, runtime_read_descriptor,
        runtime_truncate_at };
    bind_streams(runtime);
    bound_runtime = runtime;
    return 1;
}

void pharaoh_windows_crt_runtime_close(PharaohWindowsCrtRuntime *runtime)
{
    uint32_t index;

    for (index = 0; index < 512u; ++index) {
        PharaohCrtFileLeaf *const stream = runtime->streams[index];
        if (stream == NULL) continue;
        if ((stream->flags & 0x83u) != 0u && runtime->stream_operations.lowio != NULL)
            (void)pharaoh_crt_close_stream_live(&runtime->stream_operations,
                stream);
        if (index >= 20u) pharaoh_crt_free(&runtime->heap, stream);
        runtime->streams[index] = NULL;
    }
    if (bound_runtime == runtime) bound_runtime = NULL;
    for (index = 0; index < runtime->lowio.capacity; ++index) {
        if ((runtime->blocks[index >> 5][index & 31u].flags & 1u) != 0u) {
            (void)pharaoh_crt_close_descriptor(&runtime->lowio, index);
        }
    }
    for (index = 0; index < 64u; ++index) {
        if (runtime->blocks[index] != NULL) {
            pharaoh_crt_free(&runtime->heap, runtime->blocks[index]);
            runtime->blocks[index] = NULL;
        }
    }
    if (runtime->header_list != 0u) {
        (void)HeapFree((HANDLE)runtime->process_heap, 0,
            (void *)(uintptr_t)runtime->header_list);
        runtime->header_list = 0u;
    }
}

uint32_t pharaoh_windows_crt_runtime_open_shared(const char *path,
    uint32_t flags, uint32_t sharing, uint32_t mode)
{
    if (bound_runtime == NULL) return UINT32_MAX;
    return pharaoh_crt_open_shared_live(&bound_runtime->open, path, flags,
        sharing, mode);
}

PharaohLegacyStream *pharaoh_windows_crt_runtime_fopen(const char *path,
    const char *mode)
{
    if (bound_runtime == NULL) return NULL;
    return pharaoh_crt_stream_open(&bound_runtime->stream_open, path, mode);
}

char *pharaoh_windows_crt_runtime_fgets(char *buffer, int32_t size,
    PharaohLegacyStream *stream)
{
    return pharaoh_crt_read_line_live(&bound_runtime->stream_operations,
        buffer, size, stream);
}

int32_t pharaoh_windows_crt_runtime_fclose(PharaohLegacyStream *stream)
{
    return pharaoh_crt_close_stream_live(&bound_runtime->stream_operations,
        stream);
}
