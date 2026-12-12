#ifndef PHARAOH_MEDIA_FILE_LIVE_H
#define PHARAOH_MEDIA_FILE_LIVE_H
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/runtime/digital_sound_stream.h"
#include "pharaoh/runtime/crt_stream_open_dispatch.h"
typedef struct PharaohScreenshotLive {
    uint8_t **buffer; /* 0x00E36C78 */
    const int32_t *width,*height; /* 0x00E38DB0,0x00E38DAC */
    const uint16_t *const *pixels; /* 0x00E92E18 */
    const uint8_t *signature; /* 0x005E0720, BM */
    PharaohCrtHeapAllocContext *heap;
    PharaohCrtLowioState *lowio;
    uint32_t (*open_shared)(const char *,uint32_t,uint32_t,uint32_t); /* 568EC2 */
    int32_t (*write_bytes)(uint32_t,const void *,uint32_t); /* 5664D5 */
} PharaohScreenshotLive;
int32_t pharaoh_screenshot_write_bitmap(const PharaohScreenshotLive *context,const char *path); /* 004CEED0 */
typedef struct PharaohMissionSpeechLive {
    const int32_t *enabled; /* 0x00F55B88 */
    const uint8_t *speech_enabled; /* 0x00E38E65 */
    const uint8_t *drive; /* 0x00E38E62 */
    const int32_t *volume; /* 0x00E38ECC */
    char *path; /* 0x00F558F4 */
    const char *prefix; /* 0x005F90B8 */
    const char *mode; /* 0x005763BC */
    const char *fallback_format; /* 0x005763B4 */
    const PharaohCrtStreamOpenContext *open;
    /* Adapt the LegacyStream record to the already ported close_stream_live owner. */
    int32_t (*close)(PharaohLegacyStream *); /* fclose 0x00561994 */
    PharaohDigitalSoundDeviceState *sound; /* 0x00E92BF8 */
    const PharaohDigitalSoundStreamCloseOperations *ops;
} PharaohMissionSpeechLive;
int32_t pharaoh_mission_speech_play(const PharaohMissionSpeechLive *c,const char *name); /* 0x00539B20 */
#endif
