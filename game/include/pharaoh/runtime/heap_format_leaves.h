#ifndef PHARAOH_RUNTIME_HEAP_FORMAT_LEAVES_H
#define PHARAOH_RUNTIME_HEAP_FORMAT_LEAVES_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/runtime/crt_startup_leaves.h"
#include "pharaoh/runtime/crt_small_heap_free.h"
#include "pharaoh/runtime/exit_and_format_wrappers.h"

typedef struct PharaohCrtHeapInitBindings {
    PharaohCrtHeapAllocContext *heap;
    void **handle; /* 0x01266A7C */
    void *(*create)(uint32_t,uint32_t,uint32_t); /* IAT 0x0056F0B8 */
    int32_t (*destroy)(void *); /* IAT 0x0056F0C0 */
} PharaohCrtHeapInitBindings;
typedef struct PharaohCrtCollationBindings {
    const uint32_t *locale; /* 0x01266944 */
    const uint32_t *codepage; /* 0x01266710 */
    int32_t (*compare)(uint32_t,uint32_t,const uint8_t *,int32_t,const uint8_t *,int32_t,uint32_t); /* 0x0056AC16 */
} PharaohCrtCollationBindings;
typedef struct PharaohCrtFloatFormatSelectBindings {
    char *(*scientific)(const double *,char *,int32_t,int32_t); /* 0x00564263 */
    char *(*fixed)(const double *,char *,int32_t); /* 0x00564367 */
    char *(*general)(const double *,char *,int32_t,int32_t); /* 0x00564445 */
} PharaohCrtFloatFormatSelectBindings;

/* 0x005653EB */
int32_t pharaoh_crt_initialize_process_heap(const PharaohCrtHeapInitBindings *c,int32_t mode);
/* 0x0056489E */
void pharaoh_crt_release_file_buffer(PharaohCrtSmallHeapFreeContext *heap,PharaohCrtFileLeaf *file);
/* 0x0056A857 */
int32_t pharaoh_crt_collate_multibyte_case_insensitive(const PharaohCrtCollationBindings *c,const uint8_t *first,const uint8_t *second,uint32_t bytes);
/* 0x0056452A */
char *pharaoh_crt_select_float_format(const PharaohCrtFloatFormatSelectBindings *c,const double *value,char *buffer,int32_t format,int32_t precision,int32_t capitals);
#endif
