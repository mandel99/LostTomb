#ifndef PHARAOH_RUNTIME_CRT_GETCWD_LIVE_H
#define PHARAOH_RUNTIME_CRT_GETCWD_LIVE_H
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/crt_runtime_leaves.h"
typedef struct PharaohCrtGetcwdContext {
    int32_t *errno_value; /* 0x01266430 */
    uint32_t *dos_error; /* 0x01266434 */
    PharaohCrtHeapAllocContext *heap;
    void *user_data;
    int32_t (*drive_type)(void *,const char root[4]); /* GetDriveTypeA, IAT 0x0056F038 */
    uint32_t (*current_directory)(void *,uint32_t capacity,char *buffer); /* GetCurrentDirectoryA, IAT 0x0056F080 */
    uint32_t (*full_path)(void *,const char *,uint32_t capacity,char *,char **); /* GetFullPathNameA, IAT 0x0056F090 */
} PharaohCrtGetcwdContext;
char *pharaoh_crt_get_drive_directory(const PharaohCrtGetcwdContext *c,uint32_t drive,char *destination,int32_t capacity); /* 0x0056240F */
#endif
