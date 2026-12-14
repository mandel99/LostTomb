#pragma once
#include <stdint.h>
#include <stddef.h>
typedef struct LocaleCodepageInfo {
    uint32_t maxCharSize;
    uint8_t defaultChar[2];
    uint8_t leadByte[12];
    uint8_t padding[2];
} LocaleCodepageInfo;
_Static_assert(offsetof(LocaleCodepageInfo,leadByte)==6,"CPINFO lead bytes");
_Static_assert(sizeof(LocaleCodepageInfo)==20,"CPINFO size");
typedef struct LocaleBridgeContext {
    int32_t *typeMode; /* 0x012666DC */
    int32_t *mapMode; /* 0x012666E0 */
    int32_t *compareMode; /* 0x0126670C */
    const uint32_t *codepage; /* 0x0126649C */
    const uint32_t *locale; /* 0x0126648C */
    void *userData;
    /* Scratch allocations model the guarded native stack probe, including failure.
       Buffers remain distinct and valid until released in LIFO order. */
    void *(*scratchAcquire)(void *,uint32_t);
    void (*scratchRelease)(void *,void *);
    int32_t (*typeW)(void *,uint32_t,const uint16_t *,int32_t,uint16_t *);
    int32_t (*typeA)(void *,uint32_t,uint32_t,const char *,int32_t,uint16_t *);
    int32_t (*mapW)(void *,uint32_t,uint32_t,const uint16_t *,int32_t,void *,int32_t);
    int32_t (*mapA)(void *,uint32_t,uint32_t,const char *,int32_t,void *,int32_t);
    int32_t (*compareW)(void *,uint32_t,uint32_t,const uint16_t *,int32_t,const uint16_t *,int32_t);
    int32_t (*compareA)(void *,uint32_t,uint32_t,const char *,int32_t,const char *,int32_t);
    int32_t (*mbToWide)(void *,uint32_t,uint32_t,const char *,int32_t,uint16_t *,int32_t);
    int32_t (*wideToMb)(void *,uint32_t,uint32_t,const uint16_t *,int32_t,void *,int32_t);
    int32_t (*cpInfo)(void *,uint32_t,LocaleCodepageInfo *);
} LocaleBridgeContext;
int32_t CrtLocaleStringTypeLive(const LocaleBridgeContext *c,uint32_t type,const char *s,int32_t n,uint16_t *out,uint32_t cp,uint32_t locale,int32_t strict); /* 00569335 */
int32_t CrtLocaleMapStringLive(const LocaleBridgeContext *c,uint32_t locale,uint32_t flags,const char *s,int32_t n,void *out,int32_t cap,uint32_t cp,int32_t strict); /* 0056947E */
int32_t CrtLocaleCompareStringLive(const LocaleBridgeContext *c,uint32_t locale,uint32_t flags,const char *a,int32_t na,const char *b,int32_t nb,uint32_t cp); /* 0056AC16 */
