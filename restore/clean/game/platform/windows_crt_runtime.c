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

int32_t pharaoh_windows_crt_runtime_bind(PharaohWindowsCrtRuntime *runtime,
    PharaohCrtErrorState *errors)
{
    void *list;

    memset(runtime, 0, sizeof *runtime);
    runtime->errors = errors;
    runtime->lowio = (PharaohCrtLowioState){ runtime->blocks, 0, 0,
        &errors->dos_error, &errors->errno_value };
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
    bound_runtime = runtime;
    return 1;
}

void pharaoh_windows_crt_runtime_close(PharaohWindowsCrtRuntime *runtime)
{
    uint32_t index;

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
