#ifndef PHARAOH_EXCEPTION_FILTER_LIVE_H
#define PHARAOH_EXCEPTION_FILTER_LIVE_H
#include "pharaoh/runtime/crt_cxx_eh.h"
typedef struct PharaohUnhandledExceptionPointers {
    PharaohCrtEhRecord *record;
    void *machine_context;
} PharaohUnhandledExceptionPointers;
#if defined(_MSC_VER) && defined(_M_IX86)
#define PHARAOH_FILTER_CALL __stdcall
#else
#define PHARAOH_FILTER_CALL
#endif
typedef int32_t (PHARAOH_FILTER_CALL *PharaohUnhandledExceptionFilter)(PharaohUnhandledExceptionPointers *);
typedef struct PharaohUnhandledFilterLive {
    PharaohUnhandledExceptionFilter const *previous; /* 0x012666A4 */
    int32_t (*terminate)(void *); /* 0x005637EE, must not return normally */
    void *user;
} PharaohUnhandledFilterLive;
int32_t pharaoh_crt_unhandled_exception_filter_live(const PharaohUnhandledFilterLive *,PharaohUnhandledExceptionPointers *); /* 0x0056870B */
#include "pharaoh/runtime/crt_signal_table.h"
typedef struct PharaohExceptionFilterLive {
    PharaohCrtSignalLookupRecord *records; /* 0x006050D0 */
    const uint32_t *record_count; /* 0x00605150 */
    const int32_t *fpe_start; /* 0x00605148 */
    const int32_t *fpe_count; /* 0x0060514C */
    uint32_t *exception_info; /* 0x01266594 */
    int32_t *fpe_code; /* 0x00605154 */
    void *user;
    int32_t (*unhandled)(void *user_data,uint32_t info); /* UnhandledExceptionFilter, IAT 0x0056F0E8 */
    void (*invoke_one)(void *,uint32_t,int32_t);
    void (*invoke_two)(void *,uint32_t,int32_t,int32_t);
} PharaohExceptionFilterLive;
int32_t pharaoh_crt_exception_filter_live(const PharaohExceptionFilterLive *,uint32_t,uint32_t); /* 0x005677B8 */
#endif
