#pragma once
#include "runtime/CrtHeapAlloc.h"
#include "runtime/CrtLowio.h"
#include "runtime/DigitalSoundStream.h"
#include "runtime/CrtStreamOpenDispatch.h"
typedef struct ScreenshotLive {
    uint8_t **buffer; /* 0x00E36C78 */
    const int32_t *width,*height; /* 0x00E38DB0,0x00E38DAC */
    const uint16_t *const *pixels; /* 0x00E92E18 */
    const uint8_t *signature; /* 0x005E0720, BM */
    CrtHeapAllocContext *heap;
    CrtLowioState *lowio;
    uint32_t (*openShared)(const char *,uint32_t,uint32_t,uint32_t); /* 568EC2 */
    int32_t (*writeBytes)(uint32_t,const void *,uint32_t); /* 5664D5 */
} ScreenshotLive;
int32_t ScreenshotWriteBitmap(const ScreenshotLive *context,const char *path); /* 004CEED0 */
typedef struct MissionSpeechLive {
    const int32_t *enabled; /* 0x00F55B88 */
    const uint8_t *speechEnabled; /* 0x00E38E65 */
    const uint8_t *drive; /* 0x00E38E62 */
    const int32_t *volume; /* 0x00E38ECC */
    char *path; /* 0x00F558F4 */
    const char *prefix; /* 0x005F90B8 */
    const char *mode; /* 0x005763BC */
    const char *fallbackFormat; /* 0x005763B4 */
    const CrtStreamOpenContext *open;
    /* Adapt the LegacyStream record to the already ported close_stream_live owner. */
    int32_t (*close)(LegacyStream *); /* fclose 0x00561994 */
    DigitalSoundDeviceState *sound; /* 0x00E92BF8 */
    const DigitalSoundStreamCloseOperations *ops;
} MissionSpeechLive;
int32_t MissionSpeechPlay(const MissionSpeechLive *c,const char *name); /* 0x00539B20 */
