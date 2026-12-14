#pragma once

#include <stddef.h>
#include <stdint.h>

#include "runtime/CrtIostream.h"
#include "runtime/CrtLowio.h"

typedef int32_t (*CrtIntCallback)(void *context);
typedef void (*CrtVoidCallback)(void *context);
typedef void (*CrtFreeCallback)(void *context, void *pointer);

/* Per-sample 3D state (0x28 bytes) and cache entry (0x0C bytes) of the
   native sound manager object. */
typedef struct CrtSpatialSample {
    uint8_t reserved00[0x18];
    int32_t cacheIndex;
    uint8_t reserved1c[0x0c];
} CrtSpatialSample;

typedef struct CrtSpatialCacheEntry {
    uint8_t reserved00[8];
    int32_t users;
} CrtSpatialCacheEntry;

/* The 3D part of the native sound manager object (ECX receiver). */
typedef struct CrtSpatialRuntime {
    uint8_t reserved000[0x1e4];
    int32_t sampleCount;
    void *provider;
    void *providerReady;
    void **sampleHandles;
    CrtSpatialSample *samples;
    CrtSpatialCacheEntry *cacheEntries;
    int32_t environment;
    int32_t disabled;
} CrtSpatialRuntime;

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(CrtSpatialSample) == 0x28 &&
    offsetof(CrtSpatialSample, cacheIndex) == 0x18 &&
    sizeof(CrtSpatialCacheEntry) == 0x0c &&
    offsetof(CrtSpatialRuntime, sampleCount) == 0x1e4 &&
    offsetof(CrtSpatialRuntime, providerReady) == 0x1ec &&
    offsetof(CrtSpatialRuntime, cacheEntries) == 0x1f8 &&
    offsetof(CrtSpatialRuntime, disabled) == 0x200,
    "native sound manager 3D fields");
#endif

/* The Miles 3D imports the native calls through its IAT. Their F32 operands
   are forwarded as binary32 bit patterns, as the native copies the DWORDs. */
typedef struct CrtSpatialOperations {
    void *context;
    int32_t (*sampleStatus)(void *context, void *sample); /* IAT 0x0056F27C */
    void (*setPosition)(void *context, void *sample,
        uint32_t x, uint32_t y, uint32_t z); /* IAT 0x0056F268 */
    void (*setOrientation)(void *context, void *sample,
        uint32_t forwardX, uint32_t forwardY, uint32_t forwardZ,
        uint32_t upX, uint32_t upY, uint32_t upZ); /* IAT 0x0056F2A8 */
    void (*updatePosition)(void *context, void *sample,
        uint32_t milliseconds); /* IAT 0x0056F294 */
    void (*setProviderPreference)(void *context, void *provider,
        const char *name, const int32_t *value); /* IAT 0x0056F270 */
    const char *environmentPreference; /* 0x006047E8, "EAX environment selection" */
} CrtSpatialOperations;

typedef struct CrtByteStream {
    uintptr_t vtable;
    uint32_t bufferOwned;
    uint32_t characterMode;
    int32_t state;
    uint8_t *bufferBegin;
    uint8_t *writeBegin;
    uint8_t *writeCurrent;
    uint8_t *bufferEnd;
    uint32_t reserved20;
    uint8_t *readBegin;
    uint8_t *readCurrent;
    uint8_t *readEnd;
    int32_t (*writeOne)(void *context, uint32_t value);
    int32_t (*sync)(void *context);
    void *context;
} CrtByteStream;

/* The atexit table: begin and next pointers; its capacity is the heap
   block size, which grows by four entries through realloc. */
typedef struct CrtExitRegistry {
    uintptr_t *begin;
    uintptr_t *next;
    size_t (*blockSize)(void *block);
    void *(*resize)(void *block, size_t size);
} CrtExitRegistry;

typedef struct CrtLowioLeafRecord {
    intptr_t handle;
    uint8_t flags;
    uint8_t pipeCharacter;
    uint16_t reserved;
} CrtLowioLeafRecord;

/* _commit context: the descriptor table and errno globals, plus the two
   imports the native calls after resolving the OS handle. */
typedef struct CrtLowioLeafState {
    CrtLowioState *lowio;
    void *context;
    int32_t (*flushBuffers)(void *context, uint32_t handle); /* FlushFileBuffers, IAT 0x0056F088 */
    uint32_t (*lastError)(void *context); /* GetLastError, IAT 0x0056F100 */
} CrtLowioLeafState;

/* The native 0x20-byte FILE record (stdout 0x006049C0, stderr 0x006049E0,
   pool entries allocated with 0x20 bytes by 00564A39). */
typedef struct CrtFileLeaf {
    uint8_t *current;
    int32_t count;
    uint8_t *base;
    uint32_t flags;
    uint32_t descriptor;
    uint32_t characterBuffer;
    int32_t bufferSize;
    char *temporaryName;
} CrtFileLeaf;

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(CrtFileLeaf) == 0x20, "native FILE size");
_Static_assert(offsetof(CrtFileLeaf, temporaryName) == 0x1c,
    "native FILE temporary-name offset");
#endif

/* The buffer flush 00562C25 calls the low-level write 005664D5 directly. */
typedef struct CrtFileWriteContext {
    void *userData;
    int32_t (*writeBytes)(void *userData, uint32_t descriptor,
        const uint8_t *bytes, int32_t count); /* 0x005664D5 */
} CrtFileWriteContext;

typedef struct CrtTypeInfoLeaf {
    uintptr_t vtable;
    char *name;
} CrtTypeInfoLeaf;

void CrtSpatialRefreshCacheUsers(CrtSpatialRuntime *runtime,
    const CrtSpatialOperations *o); /* 0x0055FBD8 */
void CrtSpatialSetEnvironment(CrtSpatialRuntime *runtime,
    const CrtSpatialOperations *o, int32_t value); /* 0x0055FEC8 */
void CrtSpatialSetPosition(CrtSpatialRuntime *runtime,
    const CrtSpatialOperations *o, int32_t index,
    uint32_t x, uint32_t y, uint32_t z); /* 0x00560113 */
void CrtSpatialSetOrientation(CrtSpatialRuntime *runtime,
    const CrtSpatialOperations *o, int32_t index,
    uint32_t forwardX, uint32_t forwardY, uint32_t forwardZ,
    uint32_t upX, uint32_t upY, uint32_t upZ); /* 0x00560150 */
void CrtSpatialUpdateActive(CrtSpatialRuntime *runtime,
    const CrtSpatialOperations *o); /* 0x00560199 */
/* ios::~ios and ios::init: an owned buffer is deleted through its virtual
   scalar deleting destructor. */
void CrtIosDestroy(CrtIos *ios);                                  /* 0x00560648 */
void CrtIosInit(CrtIos *ios, CrtStreambuf *buffer);        /* 0x00560671 */
/* streambuf::sputc, ostream::opfx and ostream::flush over the native objects. */
int32_t CrtStreambufPut(CrtStreambuf *buffer, int32_t character); /* 0x00560B2A */
int32_t CrtOstreamPrefix(CrtOstream *stream);                     /* 0x00560BFD */
CrtOstream *CrtOstreamFlush(CrtOstream *stream);           /* 0x00560CCF */
void CrtByteStreamDestroy(CrtByteStream *stream,
    uintptr_t streamVtable, CrtFreeCallback release, void *context);
int32_t CrtByteStreamWrite(CrtStreambuf *stream,
    const uint8_t *bytes, int32_t count);
int32_t CrtStreambufPutback(CrtStreambuf *buffer, char character); /* 0x00561178 */
int32_t CrtRuntimeInitialize(CrtVoidCallback bindFormats,
    CrtIntCallback detectCpu, CrtIntCallback initializeControl,
    int32_t *floatingPointPresent, void *context);
/* Returns the stored callback, or 0 when the table cannot grow. */
uintptr_t CrtExitRegistryAppend(CrtExitRegistry *registry, uintptr_t callback);
int32_t CrtRegisterExitCallback(CrtExitRegistry *registry, uintptr_t callback);
int32_t CrtDriveIsValid(uint32_t driveIndex,
    int32_t (*driveType)(void *context, const char root[4]), void *context);
int32_t CrtFlushDescriptor(CrtLowioLeafState *state, uint32_t descriptor);
int32_t CrtFlushStream(CrtLowioLeafState *lowio,
    CrtFileLeaf *stream, const CrtFileWriteContext *writer);
int32_t CrtFlushFileBuffer(CrtFileLeaf *stream,
    const CrtFileWriteContext *writer);
void CrtTypeInfoDestroy(CrtTypeInfoLeaf *info,
    uintptr_t typeInfoVtable, CrtFreeCallback release, void *context);
CrtTypeInfoLeaf *CrtTypeInfoScalarDelete(CrtTypeInfoLeaf *info,
    uint8_t flags, uintptr_t typeInfoVtable,
    CrtFreeCallback release, void *context);
uint32_t CrtCpuFeatureFallback(void);
uint32_t CrtDetectFloatingPoint(void);
void CrtMoveStringBy(char *text, size_t offset);
struct LowioWriteLive;
/* 0x00565307: native (value, FILE, written); flush is the C-only binding of
   _flsbuf 0x00564AB1. */
void CrtOutputCharacter(uint32_t value, CrtFileLeaf *stream,
    int32_t *written, const struct LowioWriteLive *flush);
