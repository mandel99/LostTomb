#pragma once
#include "runtime/CrtHeapAlloc.h"
#include "runtime/CrtFileLength.h"
typedef struct QuotedSettingKey { uint32_t tag; const char *key; } QuotedSettingKey;
typedef struct QuotedSettings { const QuotedSettingKey *keys; char **values; char *buffer; int32_t count; uint32_t reserved; } QuotedSettings;
typedef struct QuotedSettingsContext {
    CrtHeapAllocContext *heap;
    CrtLowioState *lowio;
    void *user;
    CrtFileStream *(*open)(void *,const char *,const char *); /* 00561A0A */
    uint32_t (*read)(void *,void *,uint32_t,uint32_t,CrtFileStream *); /* 00561CA1 */
    int32_t (*close)(void *,CrtFileStream *); /* 00561994 */
    int32_t (*compareCase)(void *,const char *,const char *); /* 00562370 */
} QuotedSettingsContext;
/* Valid native inputs: nonnegative file length, closed quotes and in-bounds continuation offsets. */
QuotedSettings *QuotedSettingsConstructLive(const QuotedSettingsContext *,QuotedSettings *,const char *,const QuotedSettingKey *); /* 004CBA60 */
