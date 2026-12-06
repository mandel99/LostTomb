#ifndef PHARAOH_RUNTIME_STREAM_AND_TEXT_LEAVES_H
#define PHARAOH_RUNTIME_STREAM_AND_TEXT_LEAVES_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/runtime/crt_iostream.h"
#include "pharaoh/runtime/crt_heap_alloc.h"

typedef struct PharaohCrtCharacterOutput {
    uint8_t **cursor;
    int32_t *remaining;
    int32_t (*overflow)(void *context,uint32_t value);
    void *context;
} PharaohCrtCharacterOutput;
typedef struct PharaohCrtBufferAllocation {
    uint32_t *allocation_count; /* 0x0126640C */
    PharaohCrtHeapAllocContext *heap;
} PharaohCrtBufferAllocation;
typedef struct PharaohCrtWideCharBindings {
    const uint32_t *locale; /* 0x0126648C */
    const uint32_t *codepage; /* 0x0126649C */
    const int32_t *max_bytes; /* 0x00604E64 */
    int32_t *error; /* 0x01266430 */
    int32_t (*convert)(uint32_t,uint32_t,const uint16_t *,int32_t,char *,int32_t,const char *,int32_t *); /* IAT 0x0056F0F0 */
} PharaohCrtWideCharBindings;
/* 0x0053DFD0 */
void pharaoh_crt_strstream_destroy_at_14(const PharaohCrtIostreamHost *host,void *object);
/* 0x0056533C */
void pharaoh_crt_output_repeat(const PharaohCrtCharacterOutput *out,uint32_t value,int32_t count,int32_t *written);
/* 0x0056536D */
void pharaoh_crt_output_span(const PharaohCrtCharacterOutput *out,const int8_t *text,int32_t count,int32_t *written);
/* 0x0056917B */
uint8_t *pharaoh_crt_allocate_file_buffer(const PharaohCrtBufferAllocation *c,PharaohCrtFileLeaf *file);
/* 0x005691E5 */
int32_t pharaoh_crt_wide_char_to_multibyte(const PharaohCrtWideCharBindings *c,char *destination,uint16_t value);
#endif
