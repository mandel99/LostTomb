#ifndef PHARAOH_RUNTIME_CRT_STARTUP_LEAVES_H
#define PHARAOH_RUNTIME_CRT_STARTUP_LEAVES_H

#include <stdint.h>

#include "pharaoh/runtime/crt_heap_alloc.h"

typedef void (*PharaohCrtInitializer)(void);

typedef struct PharaohCrtCodepageState {
    uint32_t *use_system_codepage;     /* 0x012666E4 */
    const int32_t *locale_codepage;    /* 0x0126649C */
} PharaohCrtCodepageState;

/* Complete typed C translations of statically linked CRT entries. */
void pharaoh_crt_initterm(PharaohCrtInitializer *begin, PharaohCrtInitializer *end);      /* 0x005647A8 */
int32_t pharaoh_crt_small_heap_init(PharaohCrtHeapAllocContext *c);                       /* 0x00565427 */
int32_t pharaoh_crt_validate_read(const void *pointer, uint32_t size);                    /* 0x0056876F */
int32_t pharaoh_crt_validate_write(void *pointer, uint32_t size);                         /* 0x0056878B */
int32_t pharaoh_crt_validate_execute(void (*function)(void));                             /* 0x005687A7 */
int32_t pharaoh_crt_system_codepage(const PharaohCrtCodepageState *s, int32_t codepage);  /* 0x005699CA */

#endif
