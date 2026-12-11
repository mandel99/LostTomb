#ifndef PHARAOH_AMBIENT_TILE_LIVE_H
#define PHARAOH_AMBIENT_TILE_LIVE_H
#include "pharaoh/runtime/digital_sound_device.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/building/type_queries.h"
/* Sample rows: a terrain row holds eleven sample ids and their count at [11];
   a building row holds four and the count at [4]. */
typedef int32_t PharaohAmbientTerrainSampleRow[12];
typedef int32_t PharaohAmbientBuildingSampleRow[5];
typedef struct PharaohAmbientTileLive {
    const int32_t *enabled; /* 0x00F55B88 */
    const int32_t *fullscreen; /* 0x00F53F78 */
    const int32_t *fullscreen_width; /* 0x00F53F60 */
    const int32_t *window_width; /* 0x00F53F64 */
    const int32_t *height; /* 0x00E38D98 */
    const int32_t *volume; /* 0x00E38ED0 */
    const uint8_t *ambient_enabled; /* 0x00E38EC0 */
    const int16_t *building_ids; /* 0x00B4E6FC */
    const uint32_t *terrain; /* 0x00AF598C */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohAmbientTerrainSampleRow *terrain_samples; /* 0x00F54550 */
    const PharaohAmbientBuildingSampleRow *building_samples; /* 0x00F54670 */
    /* Temple subtype 13, 11 and the others. */
    const PharaohAmbientBuildingSampleRow *temple_samples[3]; /* 0x00F54990, 0x00F549E0, 0x00F549F4 */
    PharaohCrtRandom *random; /* 0x00604950 */
    PharaohDigitalSoundRequest *request; /* 0x00E92DA8 */
    PharaohDigitalSoundDeviceState *device; /* 0x00E92BF8 */
    const PharaohDigitalSoundDeviceOperations *operations;
    void *user;
    int32_t (*pixel_to_grid)(void *,int32_t,int32_t,int32_t); /* 0x00430960 */
    /* x87 FILD width; FDIVR float 128.0 (EXE 570150); FILD x; FMUL; FTOL.
       Host preserves original x87 precision/control state and exception behaviour. */
    int32_t (*pan_x87)(void *,int32_t,int32_t);
} PharaohAmbientTileLive;
void pharaoh_ambient_tile_play_live(const PharaohAmbientTileLive *); /* 0x0053ACF0 */
#endif
