#pragma once

#include "runtime/CrtLowio.h"
#include "runtime/CrtErrorTranslation.h"
#include "runtime/CrtHeapAlloc.h"
#include "runtime/CrtSmallHeapFree.h"
#include "runtime/CrtNewHandlerDispatch.h"
#include "runtime/EnvironmentAndDescriptors.h"
#include "runtime/LowioOpenLive.h"
#include "runtime/LowioReadLive.h"
#include "runtime/LowioWriteLive.h"
#include "runtime/CrtIoExtensions.h"
#include "runtime/CrtStreamOpenDispatch.h"
#include "runtime/CrtStreamOperationsLive.h"
#include "runtime/StreamAndTextLeaves.h"

/* The CRT file layer the saved-game writer 0x004D4E20 runs on: the lowio
   descriptor table 0x01266960 with its capacity 0x01266A60, the heap globals
   0x01266A64..0x01266A7C behind the allocator 0x00561B68, and the live
   records the reconstructed open 0x00568EC2, read 0x005660ED and write
   0x005664D5 take. One host owner holds all of them.

   The buffered stream layer fopen 0x00561A0A, fgets 0x00561E4D and fclose
   0x00561994 run on the stream table 0x01266A90 the CRT start-up fills:
   _nstream 0x01267AA0 is 512, the first 20 entries are the static records
   0x006049A0 (stdin 0x101 on the 4 KiB buffer 0x01266AA0, stdout and
   stderr 2), and a GUI process without standard handles gives the three
   descriptor -1. Further records come from the allocator 0x00561B68.

   The write record's stdout/stderr 0x006049C0/0x006049E0, invalid record
   and buffer allocator and the multibyte mode table stay NULL: only the
   buffered put-byte 0x00564AB1 reads them, and this host writes no
   buffered stream. */
typedef struct WindowsCrtRuntime {
    CrtLowioRecord *blocks[64];   /* 0x01266960 */
    /* The capacity 0x01266A60 lives in the lowio state; the descriptor
       allocator 0x00566840 points at that one cell. */
    CrtLowioState lowio;
    CrtErrorState *errors;        /* the host's single errno/doserrno */
    uint32_t defaultMode;               /* 0x01266708 */
    uint32_t creationMask;              /* 0x01266438 */
    uint32_t smallThreshold;            /* 0x00604C54, 0x3f8 in the pinned exe */
    uint32_t headerCapacity;            /* 0x01266A64 */
    uint32_t deferGroup;                /* 0x01266A68 */
    uint32_t deferScan;                 /* 0x01266A6C */
    CrtSmallHeapState *headerDefer; /* 0x01266A70 */
    uint32_t headerCount;               /* 0x01266A74 */
    uint32_t headerList;                /* 0x01266A78 */
    void *processHeap;                  /* 0x01266A7C */
    CrtNewHandlerState newHandler;
    int32_t newMode;                    /* 0x0126647C */
    CrtSmallHeapFreeContext smallHeap;
    CrtHeapAllocContext heap;
    CrtDescriptorAllocate descriptors;
    LowioReadLive read;
    LowioWriteLive write;
    LowioOpenLive open;
    CrtFileLeaf standardStreams[20]; /* 0x006049A0 */
    uint8_t standardInputBuffer[0x1000];   /* 0x01266AA0 */
    CrtFileLeaf *streams[512];        /* calloc'd table behind 0x01266A90 */
    uint32_t streamDefaultFlags;           /* 0x012666D8 */
    uint32_t openStreamCount;              /* 0x0126640C */
    CrtLowioRecord invalidRecord;    /* 0x00604E70 */
    LegacyStreamPool streamPool;
    CrtStreamModeContext streamMode;
    CrtStreamOpenContext streamOpen;
    CrtFileWriteContext streamWriter;
    CrtBufferAllocation streamBuffers;
    CrtFileReadContext streamRead;
    CrtStreamOperationsLive streamOperations;
} WindowsCrtRuntime;

/* Binds the table over the given errno cells. Returns 0 when the header list
   the small heap 0x00565AC4 grows cannot be reserved. */
int32_t WindowsCrtRuntimeBind(WindowsCrtRuntime *runtime,
    CrtErrorState *errors);
void WindowsCrtRuntimeClose(WindowsCrtRuntime *runtime);
/* The 0x00568EC2 adapter the save/load live records take. It reaches the
   bound runtime through the single host instance. */
uint32_t WindowsCrtRuntimeOpenShared(const char *path,
    uint32_t flags, uint32_t sharing, uint32_t mode);
/* The fopen 0x00561A0A, fgets 0x00561E4D and fclose 0x00561994 adapters the
   live records take; they reach the bound runtime the same way. */
LegacyStream *WindowsCrtRuntimeFopen(const char *path,
    const char *mode);
char *WindowsCrtRuntimeFgets(char *buffer, int32_t size,
    LegacyStream *stream);
int32_t WindowsCrtRuntimeFclose(LegacyStream *stream);
