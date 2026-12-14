#include "platform/WindowsCrtRuntime.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>

_Static_assert(sizeof(CrtLowioLeafRecord) ==
    sizeof(CrtLowioRecord),
    "the descriptor allocator shares the lowio table 0x01266960");

/* The native tables are process globals and the open adapter 0x00568EC2 the
   save record takes carries no user pointer, so the one bound runtime is
   reachable from it. */
static WindowsCrtRuntime *boundRuntime;

static uint32_t RuntimeLastError(void) { return (uint32_t)GetLastError(); }

static uint32_t OpenLastError(void *user)
{ (void)user; return (uint32_t)GetLastError(); }

static int32_t RuntimeWriteFile(uint32_t handle, const void *data,
    uint32_t bytes, uint32_t *written)
{
    DWORD done = 0;
    const BOOL result = WriteFile((HANDLE)(uintptr_t)handle, data,
        (DWORD)bytes, &done, NULL);
    *written = (uint32_t)done;
    return result != 0;
}

static int32_t RuntimeReadFile(uint32_t handle, void *data, uint32_t bytes,
    uint32_t *readBytes)
{
    DWORD done = 0;
    const BOOL result = ReadFile((HANDLE)(uintptr_t)handle, data,
        (DWORD)bytes, &done, NULL);
    *readBytes = (uint32_t)done;
    return result != 0;
}

static int32_t RuntimeSetEndOfFile(uint32_t handle)
{ return SetEndOfFile((HANDLE)(uintptr_t)handle) != 0; }

static uint32_t RuntimeAllocateDescriptor(void *user)
{
    WindowsCrtRuntime *const r = user;
    const int32_t fd = CrtAllocateDescriptor(&r->descriptors);
    return fd < 0 ? UINT32_MAX : (uint32_t)fd;
}

static uint32_t RuntimeCreateFile(void *user, const char *path,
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

static uint32_t RuntimeFileType(void *user, uint32_t handle)
{ (void)user; return (uint32_t)GetFileType((HANDLE)(uintptr_t)handle); }

static void RuntimeCloseHandle(void *user, uint32_t handle)
{ (void)user; (void)CloseHandle((HANDLE)(uintptr_t)handle); }

static int32_t RuntimeReadDescriptor(void *user, uint32_t fd, void *data,
    uint32_t bytes)
{
    WindowsCrtRuntime *const r = user;
    return CrtReadDescriptorLive(&r->read, fd, data, bytes);
}

static int32_t RuntimeTruncateAt(void *user, uint32_t fd, uint32_t length)
{
    WindowsCrtRuntime *const r = user;
    return CrtResizeFileLive(&r->write, fd, (int32_t)length);
}

static int32_t RuntimeOpenDescriptor(void *user, const char *path,
    uint32_t flags, int32_t sharing, uint32_t permissions)
{
    WindowsCrtRuntime *const r = user;
    return (int32_t)CrtOpenSharedLive(&r->open, path, flags,
        (uint32_t)sharing, permissions);
}

static void *RuntimeAllocateStream(void *user, size_t bytes)
{
    WindowsCrtRuntime *const r = user;
    return CrtMalloc(&r->heap, bytes);
}

static int32_t RuntimeWriteStream(void *user, uint32_t fd,
    const uint8_t *bytes, int32_t count)
{
    WindowsCrtRuntime *const r = user;
    return CrtWriteDescriptorLive(&r->write, fd, bytes,
        (uint32_t)count);
}

/* 0x0056917B, 0x005660ED, 0x00566014, 0x0056637D and 0x0056489E take no
   user pointer; like the open adapter they reach the bound runtime. */
static void RuntimeAllocateBuffer(CrtFileLeaf *file)
{
    (void)CrtAllocateFileBuffer(&boundRuntime->streamBuffers,
        file);
}

static int32_t RuntimeReadStream(uint32_t fd, uint8_t *data, int32_t bytes)
{
    return CrtReadDescriptorLive(&boundRuntime->read, fd, data,
        (uint32_t)bytes);
}

static int32_t RuntimeFillStream(CrtFileLeaf *file)
{
    return (int32_t)CrtFileRefill(&boundRuntime->streamRead,
        file);
}

static int32_t RuntimeTellStream(CrtFileLeaf *file)
{
    return CrtTellStreamLive(&boundRuntime->lowio, file);
}

static void RuntimeReleaseStreamBuffer(CrtFileLeaf *file)
{
    CrtReleaseFileBuffer(&boundRuntime->smallHeap, file);
}

/* The CRT start-up 0x0056372F: _nstream 0x01267AA0 becomes 512 and the
   first 20 table entries point at the static records 0x006049A0, whose
   stdin/stdout/stderr hold 0x101/2/2 with descriptors 0/1/2 until the
   missing standard handles of a GUI process turn them into -1. */
static void BindStreams(WindowsCrtRuntime *runtime)
{
    uint32_t index;

    for (index = 0; index < 20u; ++index)
        runtime->streams[index] = &runtime->standardStreams[index];
    runtime->standardStreams[0].current = runtime->standardInputBuffer;
    runtime->standardStreams[0].base = runtime->standardInputBuffer;
    runtime->standardStreams[0].flags = 0x101u;
    runtime->standardStreams[0].bufferSize = 0x1000;
    runtime->standardStreams[1].flags = 2u;
    runtime->standardStreams[2].flags = 2u;
    for (index = 0; index < 3u; ++index)
        runtime->standardStreams[index].descriptor = UINT32_MAX;
    /* 0x00604E70: handle -1, no flags, pipe character 0x0A. */
    runtime->invalidRecord.handle = UINT32_MAX;
    runtime->invalidRecord.reserved05[0] = 0x0au;
    runtime->streamPool = (LegacyStreamPool){ runtime->streams,
        512, RuntimeAllocateStream, runtime };
    runtime->streamMode = (CrtStreamModeContext){
        &runtime->streamDefaultFlags, &runtime->openStreamCount, runtime,
        RuntimeOpenDescriptor };
    runtime->streamOpen = (CrtStreamOpenContext){
        &runtime->streamPool, &runtime->streamMode };
    runtime->streamWriter = (CrtFileWriteContext){ runtime,
        RuntimeWriteStream };
    runtime->streamBuffers = (CrtBufferAllocation){
        &runtime->openStreamCount, &runtime->heap };
    runtime->streamRead = (CrtFileReadContext){ runtime->blocks,
        &runtime->invalidRecord, RuntimeAllocateBuffer,
        RuntimeReadStream };
    runtime->streamOperations = (CrtStreamOperationsLive){
        &runtime->lowio, &runtime->smallHeap, runtime->errors->errnoValue,
        RuntimeFillStream, RuntimeTellStream,
        RuntimeReleaseStreamBuffer, &runtime->streamWriter };
}

int32_t WindowsCrtRuntimeBind(WindowsCrtRuntime *runtime,
    CrtErrorState *errors)
{
    void *list;

    memset(runtime, 0, sizeof *runtime);
    runtime->errors = errors;
    runtime->lowio = (CrtLowioState){ runtime->blocks, 0, 0,
        errors->dosError, errors->errnoValue };
    /* 0x00604C54 holds 0x3f8 in the pinned executable: requests up to that
       size take the small-block heap, the rest the process heap. */
    runtime->smallThreshold = 0x3f8u;
    runtime->processHeap = GetProcessHeap();
    /* The CRT reserves the small heap's header list before first use; its
       growth 0x00565AC4 reallocates this block and never allocates it. */
    runtime->headerCapacity = 0x10u;
    list = HeapAlloc((HANDLE)runtime->processHeap, HEAP_ZERO_MEMORY,
        runtime->headerCapacity * sizeof(CrtSmallHeapState));
    if (list == NULL) return 0;
    runtime->headerList = (uint32_t)(uintptr_t)list;
    /* 0x01266A6C is the allocator's round-robin cursor into that list, not a
       count: it starts at the list head, as it does after the CRT's own
       initialization. Leaving it zero makes 0x005657BB walk from address 0. */
    runtime->deferScan = runtime->headerList;
    runtime->smallHeap = (CrtSmallHeapFreeContext){
        &runtime->deferGroup, &runtime->deferScan, &runtime->headerDefer,
        &runtime->headerCount, &runtime->headerList, &runtime->processHeap
    };
    runtime->heap = (CrtHeapAllocContext){ &runtime->smallHeap,
        &runtime->headerCapacity, &runtime->smallThreshold,
        &runtime->newMode, &runtime->newHandler };
    runtime->descriptors = (CrtDescriptorAllocate){
        (CrtLowioLeafRecord **)(void *)runtime->blocks,
        &runtime->lowio.capacity, &runtime->heap };
    runtime->read = (LowioReadLive){ &runtime->lowio, errors,
        RuntimeReadFile, RuntimeLastError };
    runtime->write = (LowioWriteLive){ &runtime->lowio, errors, NULL,
        NULL, NULL, NULL, NULL, RuntimeWriteFile, RuntimeLastError,
        RuntimeSetEndOfFile };
    runtime->open = (LowioOpenLive){ &runtime->lowio, errors,
        &runtime->defaultMode, &runtime->creationMask, runtime,
        RuntimeAllocateDescriptor, RuntimeCreateFile, RuntimeFileType,
        RuntimeCloseHandle, OpenLastError, RuntimeReadDescriptor,
        RuntimeTruncateAt };
    BindStreams(runtime);
    boundRuntime = runtime;
    return 1;
}

void WindowsCrtRuntimeClose(WindowsCrtRuntime *runtime)
{
    uint32_t index;

    for (index = 0; index < 512u; ++index) {
        CrtFileLeaf *const stream = runtime->streams[index];
        if (stream == NULL) continue;
        if ((stream->flags & 0x83u) != 0u && runtime->streamOperations.lowio != NULL)
            (void)CrtCloseStreamLive(&runtime->streamOperations,
                stream);
        if (index >= 20u) CrtFree(&runtime->heap, stream);
        runtime->streams[index] = NULL;
    }
    if (boundRuntime == runtime) boundRuntime = NULL;
    for (index = 0; index < runtime->lowio.capacity; ++index) {
        if ((runtime->blocks[index >> 5][index & 31u].flags & 1u) != 0u) {
            (void)CrtCloseDescriptor(&runtime->lowio, index);
        }
    }
    for (index = 0; index < 64u; ++index) {
        if (runtime->blocks[index] != NULL) {
            CrtFree(&runtime->heap, runtime->blocks[index]);
            runtime->blocks[index] = NULL;
        }
    }
    if (runtime->headerList != 0u) {
        (void)HeapFree((HANDLE)runtime->processHeap, 0,
            (void *)(uintptr_t)runtime->headerList);
        runtime->headerList = 0u;
    }
}

uint32_t WindowsCrtRuntimeOpenShared(const char *path,
    uint32_t flags, uint32_t sharing, uint32_t mode)
{
    if (boundRuntime == NULL) return UINT32_MAX;
    return CrtOpenSharedLive(&boundRuntime->open, path, flags,
        sharing, mode);
}

LegacyStream *WindowsCrtRuntimeFopen(const char *path,
    const char *mode)
{
    if (boundRuntime == NULL) return NULL;
    return CrtStreamOpen(&boundRuntime->streamOpen, path, mode);
}

char *WindowsCrtRuntimeFgets(char *buffer, int32_t size,
    LegacyStream *stream)
{
    return CrtReadLineLive(&boundRuntime->streamOperations,
        buffer, size, stream);
}

int32_t WindowsCrtRuntimeFclose(LegacyStream *stream)
{
    return CrtCloseStreamLive(&boundRuntime->streamOperations,
        stream);
}
