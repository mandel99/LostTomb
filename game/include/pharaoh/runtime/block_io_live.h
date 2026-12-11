#ifndef PHARAOH_BLOCK_IO_LIVE_H
#define PHARAOH_BLOCK_IO_LIVE_H
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/runtime/crt_heap_alloc.h"
typedef struct PharaohBlockIoLive {
    int32_t (*read_bytes)(uint32_t,void *,uint32_t); /* 005660ED */
    int32_t (*fill_read)(PharaohCrtFileLeaf *); /* 00566014 */
    int32_t (*write_bytes)(uint32_t,const void *,uint32_t); /* 005664D5 */
    int32_t (*put_byte)(int32_t,PharaohCrtFileLeaf *); /* 00564AB1 */
    const PharaohCrtFileWriteContext *writer; /* write used by the buffer flush */
} PharaohBlockIoLive;
uint32_t pharaoh_crt_read_blocks(const PharaohBlockIoLive *,void *,uint32_t,uint32_t,PharaohCrtFileLeaf *); /* 00561CA1 */
uint32_t pharaoh_crt_write_blocks(const PharaohBlockIoLive *,const void *,uint32_t,uint32_t,PharaohCrtFileLeaf *); /* 00561F5F */
typedef struct PharaohEnvironmentBlockLive {
    int32_t *mode; /* 0x0126669C */
    uint16_t *(*get_wide)(void); /* GetEnvironmentStringsW, IAT 0x0056F108 */
    char *(*get_ansi)(void); /* GetEnvironmentStrings, IAT 0x0056F0F4 */
    int32_t (*release_wide)(uint16_t *); /* FreeEnvironmentStringsW, IAT 0x0056F0FC */
    int32_t (*release_ansi)(char *); /* FreeEnvironmentStringsA, IAT 0x0056F0EC */
    int32_t (*wide_to_multibyte)(uint32_t,uint32_t,const uint16_t *,int32_t,char *,int32_t,const char *,int32_t *); /* WideCharToMultiByte, IAT 0x0056F0F0 */
    PharaohCrtHeapAllocContext *heap;
} PharaohEnvironmentBlockLive;
char *pharaoh_crt_environment_block(const PharaohEnvironmentBlockLive *); /* 00567C9A */
#endif
