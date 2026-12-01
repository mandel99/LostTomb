#ifndef PHARAOH_MEDIA_FILE_LIVE_H
#define PHARAOH_MEDIA_FILE_LIVE_H
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/runtime/digital_sound_stream.h"
#include "pharaoh/runtime/crt_stream_open_dispatch.h"
typedef struct PharaohScreenshotLive {
    uint8_t **buffer; /* E36C78 */
    const int32_t *width,*height; /* E38DB0,E38DAC */
    const uint16_t *const *pixels; /* E92E18 */
    const uint8_t *signature; /* 5E0720, BM */
    PharaohCrtHeapAllocContext *heap;
    PharaohCrtLowioState *lowio;
    uint32_t (*open_shared)(const char *,uint32_t,uint32_t,uint32_t); /* 568EC2 */
    int32_t (*write_bytes)(uint32_t,const void *,uint32_t); /* 5664D5 */
} PharaohScreenshotLive;
int32_t pharaoh_screenshot_write_bitmap(const PharaohScreenshotLive *,const char *); /* 004CEED0 */
typedef struct PharaohMissionSpeechLive {
    const int32_t *enabled; /* F55B88 */
    const uint8_t *speech_enabled,*drive; /* E38E65,E38E62 */
    const int32_t *volume; /* E38ECC */
    char *path; /* F558F4 */
    const char *prefix,*mode,*fallback_format; /* 5F90B8,5763BC,5763B4 */
    const PharaohCrtStreamOpenContext *open;
    /* Adapt the LegacyStream record to the already ported close_stream_live owner. */
    int32_t (*close)(PharaohLegacyStream *); /* 561994 */
    PharaohDigitalSoundDeviceState *sound;
    const PharaohDigitalSoundStreamCloseOperations *ops;
} PharaohMissionSpeechLive;
int32_t pharaoh_mission_speech_play(const PharaohMissionSpeechLive *,const char *); /* 00539B20 */
#endif
