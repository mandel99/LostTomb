#ifndef PHARAOH_LOWIO_WRITE_LIVE_H
#define PHARAOH_LOWIO_WRITE_LIVE_H
#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/runtime/crt_multibyte.h"
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/crt_error_translation.h"
typedef struct PharaohLowioWriteLive {
    PharaohCrtLowioState *lowio;
    PharaohCrtErrorState *errors; /* bind same errno/doserrno cells as lowio */
    const PharaohCrtMultibyteBlockTable *modes;
    PharaohCrtFileLeaf *stdout_stream,*stderr_stream; /* 0x006049C0, 0x006049E0 */
    const PharaohCrtLowioRecord *invalid_record; /* 0x00604E70 */
    void (*allocate_buffer)(PharaohCrtFileLeaf *); /* 0x0056917B */
    int32_t (*write_file)(uint32_t,const void *,uint32_t,uint32_t *); /* WriteFile, null overlapped */
    uint32_t (*last_error)(void);
    int32_t (*set_end_of_file)(uint32_t);
} PharaohLowioWriteLive;
typedef struct PharaohLowioStartupLive {
    PharaohCrtLowioState *lowio;
    PharaohCrtHeapAllocContext *heap;
    void (*fatal_error)(int32_t); /* 0x005630E0, no return */
    const uint8_t *(*startup_reserved2)(uint16_t *size); /* GetStartupInfoA adapter */
    uint32_t (*file_type)(uint32_t handle); /* GetFileType, IAT 0x0056F0E4 */
    uint32_t (*standard_handle)(int32_t which); /* GetStdHandle, IAT 0x0056F0E0 */
    void (*set_handle_count)(uint32_t count); /* SetHandleCount, IAT 0x0056F0DC */
} PharaohLowioStartupLive;
int32_t pharaoh_crt_write_descriptor_live(const PharaohLowioWriteLive *,uint32_t,const uint8_t *,uint32_t); /* 0x005664D5 */
uint32_t pharaoh_crt_flush_put_byte_live(const PharaohLowioWriteLive *,uint32_t,PharaohCrtFileLeaf *); /* 0x00564AB1 */
int32_t pharaoh_crt_resize_file_live(const PharaohLowioWriteLive *,uint32_t,int32_t); /* 0x0056A711 */
void pharaoh_crt_lowio_startup_live(const PharaohLowioStartupLive *); /* 0x00566A03 */
#endif
