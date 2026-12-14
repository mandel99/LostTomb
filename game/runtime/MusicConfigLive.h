#pragma once
#include "runtime/MusicManager.h"
#include "core/ByteTokenizer.h"
#include "runtime/CrtStreamOpenDispatch.h"
#include "runtime/CrtIntegerParseLive.h"
typedef struct MusicConfigLive {
    MusicManager *destination; /* ECX; AMBIENT affects this receiver */
    MusicManager *globalManager; /* 0x00E39180; other tracks go here */
    const uint8_t *drive; /* 0x00E38E62 */
    ByteTokenizer *tokenizer;
    const CrtStreamOpenContext *open;
    const CrtIntegerParseLive *parse;
    char *(*readLine)(char *,int32_t,LegacyStream *); /* fgets 0x00561E4D */
    int32_t (*close)(LegacyStream *); /* fclose 0x00561994 */
    const char *configPath; /* 0x005F9094 */
    const char *textMode; /* 0x005F90A0 */
    const char *binaryMode; /* 0x005763BC */
    const char *delimiters; /* 0x005F908C */
    const char *ambientMarker; /* 0x005F9084 */
    const char *ambientFlag; /* 0x005F9080 */
    const char *localFormat; /* 0x005F9070 */
    const char *mediaFormat; /* 0x005F905C */
} MusicConfigLive;
void MusicReadConfigLive(const MusicConfigLive *c); /* 0x00539250 */
