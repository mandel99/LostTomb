#ifndef PHARAOH_QUOTED_SETTINGS_LIVE_H
#define PHARAOH_QUOTED_SETTINGS_LIVE_H
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/crt_file_length.h"
typedef struct PharaohQuotedSettingKey { uint32_t tag; const char *key; } PharaohQuotedSettingKey;
typedef struct PharaohQuotedSettings { const PharaohQuotedSettingKey *keys; char **values; char *buffer; int32_t count; uint32_t reserved; } PharaohQuotedSettings;
typedef struct PharaohQuotedSettingsContext {
    PharaohCrtHeapAllocContext *heap;
    PharaohCrtLowioState *lowio;
    void *user;
    PharaohCrtFileStream *(*open)(void *,const char *,const char *); /* 00561A0A */
    uint32_t (*read)(void *,void *,uint32_t,uint32_t,PharaohCrtFileStream *); /* 00561CA1 */
    int32_t (*close)(void *,PharaohCrtFileStream *); /* 00561994 */
    int32_t (*compare_case)(void *,const char *,const char *); /* 00562370 */
} PharaohQuotedSettingsContext;
/* Valid native inputs: nonnegative file length, closed quotes and in-bounds continuation offsets. */
PharaohQuotedSettings *pharaoh_quoted_settings_construct_live(const PharaohQuotedSettingsContext *,PharaohQuotedSettings *,const char *,const PharaohQuotedSettingKey *); /* 004CBA60 */
#endif
