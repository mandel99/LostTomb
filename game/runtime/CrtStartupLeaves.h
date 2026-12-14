#pragma once

#include <stdint.h>

#include "runtime/CrtHeapAlloc.h"

typedef void (*CrtInitializer)(void);

typedef struct CrtCodepageState {
    uint32_t *useSystemCodepage;     /* 0x012666E4 */
    const int32_t *localeCodepage;    /* 0x0126649C */
} CrtCodepageState;

/* Complete typed C translations of statically linked CRT entries. */
void CrtInitterm(CrtInitializer *begin, CrtInitializer *end);      /* 0x005647A8 */
int32_t CrtSmallHeapInit(CrtHeapAllocContext *c);                       /* 0x00565427 */
int32_t CrtValidateRead(const void *pointer, uint32_t size);                    /* 0x0056876F */
int32_t CrtValidateWrite(void *pointer, uint32_t size);                         /* 0x0056878B */
int32_t CrtValidateExecute(void (*function)(void));                             /* 0x005687A7 */
int32_t CrtSystemCodepage(const CrtCodepageState *s, int32_t codepage);  /* 0x005699CA */
