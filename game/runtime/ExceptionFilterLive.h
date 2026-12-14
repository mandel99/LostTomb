#pragma once
#include "runtime/CrtCxxEh.h"
typedef struct UnhandledExceptionPointers {
    CrtEhRecord *record;
    void *machineContext;
} UnhandledExceptionPointers;
#if defined(_MSC_VER) && defined(_M_IX86)
#define FilterCall __stdcall
#else
#define FilterCall
#endif
typedef int32_t (FilterCall *UnhandledExceptionFilter)(UnhandledExceptionPointers *);
typedef struct UnhandledFilterLive {
    UnhandledExceptionFilter const *previous; /* 0x012666A4 */
    int32_t (*terminate)(void *); /* 0x005637EE, must not return normally */
    void *user;
} UnhandledFilterLive;
int32_t CrtUnhandledExceptionFilterLive(const UnhandledFilterLive *,UnhandledExceptionPointers *); /* 0x0056870B */
#include "runtime/CrtSignalTable.h"
typedef struct ExceptionFilterLive {
    CrtSignalLookupRecord *records; /* 0x006050D0 */
    const uint32_t *recordCount; /* 0x00605150 */
    const int32_t *fpeStart; /* 0x00605148 */
    const int32_t *fpeCount; /* 0x0060514C */
    uint32_t *exceptionInfo; /* 0x01266594 */
    int32_t *fpeCode; /* 0x00605154 */
    void *user;
    int32_t (*unhandled)(void *userData,uint32_t info); /* UnhandledExceptionFilter, IAT 0x0056F0E8 */
    void (*invokeOne)(void *,uint32_t,int32_t);
    void (*invokeTwo)(void *,uint32_t,int32_t,int32_t);
} ExceptionFilterLive;
int32_t CrtExceptionFilterLive(const ExceptionFilterLive *,uint32_t,uint32_t); /* 0x005677B8 */
