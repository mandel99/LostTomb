#ifndef PHARAOH_PLATFORM_WINDOWS_CRT_RUNTIME_H
#define PHARAOH_PLATFORM_WINDOWS_CRT_RUNTIME_H

#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/runtime/crt_error_translation.h"
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/crt_small_heap_free.h"
#include "pharaoh/runtime/crt_new_handler_dispatch.h"
#include "pharaoh/runtime/environment_and_descriptors.h"
#include "pharaoh/runtime/lowio_open_live.h"
#include "pharaoh/runtime/lowio_read_live.h"
#include "pharaoh/runtime/lowio_write_live.h"
#include "pharaoh/runtime/crt_io_extensions.h"
#include "pharaoh/runtime/crt_stream_open_dispatch.h"
#include "pharaoh/runtime/crt_stream_operations_live.h"
#include "pharaoh/runtime/stream_and_text_leaves.h"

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
typedef struct PharaohWindowsCrtRuntime {
    PharaohCrtLowioRecord *blocks[64];   /* 0x01266960 */
    /* The capacity 0x01266A60 lives in the lowio state; the descriptor
       allocator 0x00566840 points at that one cell. */
    PharaohCrtLowioState lowio;
    PharaohCrtErrorState *errors;        /* the host's single errno/doserrno */
    uint32_t default_mode;               /* 0x01266708 */
    uint32_t creation_mask;              /* 0x01266438 */
    uint32_t small_threshold;            /* 0x00604C54, 0x3f8 in the pinned exe */
    uint32_t header_capacity;            /* 0x01266A64 */
    uint32_t defer_group;                /* 0x01266A68 */
    uint32_t defer_scan;                 /* 0x01266A6C */
    PharaohCrtSmallHeapState *header_defer; /* 0x01266A70 */
    uint32_t header_count;               /* 0x01266A74 */
    uint32_t header_list;                /* 0x01266A78 */
    void *process_heap;                  /* 0x01266A7C */
    PharaohCrtNewHandlerState new_handler;
    int32_t new_mode;                    /* 0x0126647C */
    PharaohCrtSmallHeapFreeContext small_heap;
    PharaohCrtHeapAllocContext heap;
    PharaohCrtDescriptorAllocate descriptors;
    PharaohLowioReadLive read;
    PharaohLowioWriteLive write;
    PharaohLowioOpenLive open;
    PharaohCrtFileLeaf standard_streams[20]; /* 0x006049A0 */
    uint8_t standard_input_buffer[0x1000];   /* 0x01266AA0 */
    PharaohCrtFileLeaf *streams[512];        /* calloc'd table behind 0x01266A90 */
    uint32_t stream_default_flags;           /* 0x012666D8 */
    uint32_t open_stream_count;              /* 0x0126640C */
    PharaohCrtLowioRecord invalid_record;    /* 0x00604E70 */
    PharaohLegacyStreamPool stream_pool;
    PharaohCrtStreamModeContext stream_mode;
    PharaohCrtStreamOpenContext stream_open;
    PharaohCrtFileWriteContext stream_writer;
    PharaohCrtBufferAllocation stream_buffers;
    PharaohCrtFileReadContext stream_read;
    PharaohCrtStreamOperationsLive stream_operations;
} PharaohWindowsCrtRuntime;

/* Binds the table over the given errno cells. Returns 0 when the header list
   the small heap 0x00565AC4 grows cannot be reserved. */
int32_t pharaoh_windows_crt_runtime_bind(PharaohWindowsCrtRuntime *runtime,
    PharaohCrtErrorState *errors);
void pharaoh_windows_crt_runtime_close(PharaohWindowsCrtRuntime *runtime);
/* The 0x00568EC2 adapter the save/load live records take. It reaches the
   bound runtime through the single host instance. */
uint32_t pharaoh_windows_crt_runtime_open_shared(const char *path,
    uint32_t flags, uint32_t sharing, uint32_t mode);
/* The fopen 0x00561A0A, fgets 0x00561E4D and fclose 0x00561994 adapters the
   live records take; they reach the bound runtime the same way. */
PharaohLegacyStream *pharaoh_windows_crt_runtime_fopen(const char *path,
    const char *mode);
char *pharaoh_windows_crt_runtime_fgets(char *buffer, int32_t size,
    PharaohLegacyStream *stream);
int32_t pharaoh_windows_crt_runtime_fclose(PharaohLegacyStream *stream);

#endif
